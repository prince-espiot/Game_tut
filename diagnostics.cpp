#include "diagnostics.h"
#include "constants.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QScreen>
#include <QStandardPaths>
#include <QSysInfo>
#include <QtGlobal>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>

#include <fcntl.h>

// POSIX on macOS / iOS / Linux. Windows has the same calls under underscore names and no
// backtrace()/SIGBUS/SIGTRAP, so the crash dump there has everything except the native stack.
#if defined(Q_OS_WIN)
#include <io.h>
#include <sys/stat.h>
#define SB_STDERR_FD 2
#define SB_WRITE(fd, ptr, len) ::_write((fd), (ptr), unsigned(len))
#define SB_FSYNC(fd) ::_commit(fd)
#define SB_OPEN_TRUNC(path) ::_open((path), _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE)
#else
#include <execinfo.h>
#include <unistd.h>
#define SB_HAVE_BACKTRACE 1
#define SB_STDERR_FD STDERR_FILENO
#define SB_WRITE(fd, ptr, len) ::write((fd), (ptr), (len))
#define SB_FSYNC(fd) ::fsync(fd)
#define SB_OPEN_TRUNC(path) ::open((path), O_WRONLY | O_CREAT | O_TRUNC, 0644)
#endif

#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
#include <mach/mach.h>
#endif
#if defined(Q_OS_IOS) && __has_include(<os/proc.h>)
#include <os/proc.h>
#define SB_HAVE_OS_PROC 1
#endif

namespace {

constexpr int CrumbCount = 32;
constexpr int CrumbLen = 120;

// Signal handlers may only touch plain memory and async-signal-safe calls, so
// breadcrumbs and the last state line live in fixed char buffers, not QStrings.
char g_crumbs[CrumbCount][CrumbLen];
int g_crumbHead = 0;
char g_lastState[240];
int g_logFd = -1;
QString g_logPath;
int g_worstFrameMs = 0;
QtMessageHandler g_previousHandler = nullptr;
constexpr const char *CrashMarker = "!!! CRASH";

void rawWrite(const char *text)
{
    if (!text)
        return;
    const size_t len = strlen(text);
    if (g_logFd >= 0)
        (void)!SB_WRITE(g_logFd, text, len);
    (void)!SB_WRITE(SB_STDERR_FD, text, len);
}

void writeLine(const QString &line)
{
    const QByteArray utf8 = line.toUtf8() + '\n';
    if (g_logFd >= 0)
        (void)!SB_WRITE(g_logFd, utf8.constData(), size_t(utf8.size()));
    (void)!SB_WRITE(SB_STDERR_FD, utf8.constData(), size_t(utf8.size()));
}

QString stamp()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"));
}

// Breaking the footprint down is what tells you whether a big number is a
// problem. "heap" is memory we allocated (pixmaps, scene items, buffers) and is
// ours to fix; "mapped" is file-backed pages - overwhelmingly the statically
// linked Qt binary, which is enormous in a Debug build and is not a leak.
struct MemSnapshot {
    qint64 footprint = -1;
    qint64 heap = -1;
    qint64 mapped = -1;
    qint64 compressed = -1;
};

MemSnapshot memSnapshot()
{
    MemSnapshot m;
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    task_vm_info_data_t info;
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, task_info_t(&info), &count) == KERN_SUCCESS) {
        m.footprint = qint64(info.phys_footprint);
        m.heap = qint64(info.internal);
        m.mapped = qint64(info.external);
        m.compressed = qint64(info.compressed);
    }
#endif
    return m;
}

qint64 availableMemoryBytes()
{
#ifdef SB_HAVE_OS_PROC
    // Bytes this process can still allocate before iOS kills it.
    return qint64(os_proc_available_memory());
#endif
    return -1;
}

void dumpCrashContext(const char *reason)
{
    rawWrite("\n");
    rawWrite(CrashMarker);
    rawWrite(" ");
    rawWrite(reason);
    rawWrite("\n");

    rawWrite("last state: ");
    rawWrite(g_lastState[0] ? g_lastState : "(none recorded)");
    rawWrite("\n");

    rawWrite("breadcrumbs (oldest first):\n");
    for (int i = 0; i < CrumbCount; ++i) {
        const int idx = (g_crumbHead + i) % CrumbCount;
        if (!g_crumbs[idx][0])
            continue;
        rawWrite("  - ");
        rawWrite(g_crumbs[idx]);
        rawWrite("\n");
    }

#ifdef SB_HAVE_BACKTRACE
    rawWrite("backtrace:\n");
    void *frames[64];
    const int n = ::backtrace(frames, 64);
    if (g_logFd >= 0)
        ::backtrace_symbols_fd(frames, n, g_logFd);
    ::backtrace_symbols_fd(frames, n, SB_STDERR_FD);
#else
    rawWrite("backtrace: not available on this platform\n");
#endif
    rawWrite("!!! END CRASH\n");
    if (g_logFd >= 0)
        SB_FSYNC(g_logFd);
}

extern "C" void signalHandler(int sig)
{
    const char *name = "unknown signal";
    switch (sig) {
    case SIGSEGV: name = "SIGSEGV (bad memory access)"; break;
#ifndef Q_OS_WIN
    case SIGBUS:  name = "SIGBUS (bad address / alignment)"; break;
#endif
    case SIGABRT: name = "SIGABRT (abort - often a Qt fatal or failed assert)"; break;
    case SIGILL:  name = "SIGILL (illegal instruction)"; break;
    case SIGFPE:  name = "SIGFPE (arithmetic fault)"; break;
#ifndef Q_OS_WIN
    case SIGTRAP: name = "SIGTRAP"; break;
#endif
    default: break;
    }
    dumpCrashContext(name);

    // Restore the default and re-raise, so the OS still records its own report.
    ::signal(sig, SIG_DFL);
    ::raise(sig);
}

void terminateHandler()
{
    dumpCrashContext("std::terminate (uncaught exception)");
    ::signal(SIGABRT, SIG_DFL);
    ::abort();
}

// A warning emitted from inside the paint path can repeat every frame. Writing
// each one to the file and stderr is hundreds of syscalls a second, which turns
// the instrumentation into part of the problem, so identical consecutive
// messages are collapsed into a count.
QString g_lastMsg;
int g_repeatCount = 0;
qint64 g_lastMsgMs = 0;

void flushRepeats()
{
    if (g_repeatCount <= 0)
        return;
    const int n = g_repeatCount;
    g_repeatCount = 0;
    writeLine(QStringLiteral("%1 [W] ... previous message repeated %2 more times")
                  .arg(stamp()).arg(n));
}

void messageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    const char *tag = "";
    switch (type) {
    case QtDebugMsg:    tag = "D"; break;
    case QtInfoMsg:     tag = "I"; break;
    case QtWarningMsg:  tag = "W"; break;
    case QtCriticalMsg: tag = "C"; break;
    case QtFatalMsg:    tag = "F"; break;
    }
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (msg == g_lastMsg && type != QtFatalMsg) {
        ++g_repeatCount;
        // Report at most once a second while the same message keeps arriving.
        if (now - g_lastMsgMs < 1000)
            return;
        g_lastMsgMs = now;
        flushRepeats();
        return;
    }
    flushRepeats();
    g_lastMsg = msg;
    g_lastMsgMs = now;

    writeLine(QStringLiteral("%1 [%2] %3").arg(stamp(), QLatin1String(tag), msg));

    if (type == QtFatalMsg) {
        // qFatal is about to abort; capture context while we still can.
        dumpCrashContext(qPrintable(QStringLiteral("qFatal: %1").arg(msg)));
    }
    if (g_previousHandler)
        g_previousHandler(type, ctx, msg);
}

void replayPreviousCrash(const QString &path)
{
    QFile f(path);
    if (!f.exists() || !f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    const QByteArray body = f.readAll();
    f.close();
    if (!body.contains(CrashMarker))
        return;

    // Keep only the crash section so the console is not flooded.
    const qsizetype at = body.lastIndexOf(CrashMarker);
    (void)!SB_WRITE(SB_STDERR_FD, "\n===== PREVIOUS SESSION ENDED IN A CRASH =====\n", 47);
    const QByteArray tail = body.mid(at);
    (void)!SB_WRITE(SB_STDERR_FD, tail.constData(), size_t(tail.size()));
    (void)!SB_WRITE(SB_STDERR_FD, "===== END OF PREVIOUS CRASH =====\n\n", 35);
}

} // namespace

namespace Diag {

void install()
{
    memset(g_crumbs, 0, sizeof(g_crumbs));
    memset(g_lastState, 0, sizeof(g_lastState));

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    g_logPath = dir + QStringLiteral("/starbattle_diag.log");

    // Show the previous crash before the file is reopened for truncation.
    replayPreviousCrash(g_logPath);

    g_logFd = SB_OPEN_TRUNC(g_logPath.toLocal8Bit().constData());

    g_previousHandler = qInstallMessageHandler(messageHandler);
#if defined(Q_OS_WIN)
    for (int sig : {SIGSEGV, SIGABRT, SIGILL, SIGFPE})
#else
    for (int sig : {SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGTRAP})
#endif
        ::signal(sig, signalHandler);
    std::set_terminate(terminateHandler);

    note(QStringLiteral("=== Star Battle diagnostics ==="));
    note(QStringLiteral("log file: %1").arg(g_logPath));
    note(QStringLiteral("Qt %1 on %2 (%3)")
             .arg(QLatin1String(qVersion()), QSysInfo::prettyProductName(),
                  QSysInfo::currentCpuArchitecture()));

    QString viewport = QStringLiteral("raster");
#ifdef STAR_BATTLE_GL_VIEW
    viewport = QStringLiteral("QOpenGLWidget (FullViewportUpdate)");
#endif
    note(QStringLiteral("viewport: %1").arg(viewport));
    note(QStringLiteral("renderer flags: additiveBlend=%1 glowFlash=%2 spriteDpr=%3")
             .arg(GameConst::EnableAdditiveBlend ? QStringLiteral("on") : QStringLiteral("OFF"),
                  GameConst::EnableGlowFlash ? QStringLiteral("on") : QStringLiteral("OFF"))
             .arg(spriteDevicePixelRatio()));

    if (auto *gui = qobject_cast<QGuiApplication *>(QCoreApplication::instance())) {
        note(QStringLiteral("app devicePixelRatio: %1").arg(gui->devicePixelRatio()));
        if (QScreen *s = QGuiApplication::primaryScreen()) {
            note(QStringLiteral("screen: %1x%2 dpr %3")
                     .arg(s->size().width()).arg(s->size().height())
                     .arg(s->devicePixelRatio()));
        }
    }
    const qint64 avail = availableMemoryBytes();
    const MemSnapshot m = memSnapshot();
    // Baseline taken before any game object exists, so later heartbeats show
    // what the game itself actually added on top of Qt.
    note(QStringLiteral("memory at startup: %1 MB total"
                        " (heap %2 / mapped %3 / compressed %4) | headroom %5")
             .arg(m.footprint / (1024.0 * 1024.0), 0, 'f', 1)
             .arg(m.heap / (1024.0 * 1024.0), 0, 'f', 1)
             .arg(m.mapped / (1024.0 * 1024.0), 0, 'f', 1)
             .arg(m.compressed / (1024.0 * 1024.0), 0, 'f', 1)
             .arg(avail < 0 ? QStringLiteral("n/a")
                            : QStringLiteral("%1 MB").arg(avail / (1024.0 * 1024.0), 0, 'f', 1)));
    // The #ifdef sits outside the macro call: MSVC rejects preprocessor directives inside macro arguments.
#ifdef QT_NO_DEBUG
    const QString buildType = QStringLiteral("release");
#else
    const QString buildType =
        QStringLiteral("DEBUG (statically linked Qt debug libs are large and inflate 'mapped')");
#endif
    note(QStringLiteral("build type: %1").arg(buildType));
}

void breadcrumb(const QString &what)
{
    const QByteArray line = (stamp() + QLatin1Char(' ') + what).toUtf8();
    char *slot = g_crumbs[g_crumbHead];
    const int n = qMin(int(line.size()), CrumbLen - 1);
    memcpy(slot, line.constData(), size_t(n));
    slot[n] = '\0';
    g_crumbHead = (g_crumbHead + 1) % CrumbCount;

    writeLine(QStringLiteral("%1 [.] %2").arg(stamp(), what));
}

void note(const QString &line)
{
    writeLine(QStringLiteral("%1 [-] %2").arg(stamp(), line));
}

void noteFrameMs(int ms)
{
    if (ms > g_worstFrameMs)
        g_worstFrameMs = ms;
}

void heartbeat(int sceneItems, int level, int score, int fps)
{
    const MemSnapshot m = memSnapshot();
    const qint64 avail = availableMemoryBytes();
    const auto mb = [](qint64 v) {
        return v < 0 ? QStringLiteral("?")
                     : QStringLiteral("%1").arg(v / (1024.0 * 1024.0), 0, 'f', 1);
    };

    const QString line =
        QStringLiteral("items %1 | lvl %2 | score %3 | %4 fps | worst frame %5 ms"
                       " | mem %6 MB (heap %7 / mapped %8 / compressed %9)"
                       " | headroom %10")
            .arg(sceneItems).arg(level).arg(score).arg(fps).arg(g_worstFrameMs)
            .arg(mb(m.footprint), mb(m.heap), mb(m.mapped), mb(m.compressed),
                 avail < 0 ? QStringLiteral("n/a")
                           : QStringLiteral("%1 MB").arg(avail / (1024.0 * 1024.0), 0, 'f', 1));

    // Mirror into the fixed buffer so a crash handler can report it safely.
    const QByteArray utf8 = line.toUtf8();
    const int n = qMin(int(utf8.size()), int(sizeof(g_lastState)) - 1);
    memcpy(g_lastState, utf8.constData(), size_t(n));
    g_lastState[n] = '\0';

    writeLine(QStringLiteral("%1 [H] %2").arg(stamp(), line));
    g_worstFrameMs = 0;
}

QString logPath()
{
    return g_logPath;
}

} // namespace Diag
