#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <QString>

// Crash and runtime diagnostics.
//
// The point of this file is to turn "it crashed on the phone" into a specific
// line of evidence. It does four things:
//
//   1. Mirrors every qDebug/qWarning/qFatal into a log file on the device as
//      well as the console, so the run can be inspected after the fact.
//   2. Keeps a ring buffer of breadcrumbs - the last few significant things the
//      game did - and dumps them if the process dies.
//   3. Installs signal handlers that write the signal, the last known state and
//      a backtrace using only async-signal-safe calls.
//   4. On the next launch, reprints the previous session's crash. That matters
//      on iOS, where you often cannot watch the console at the moment it dies.
//
// Everything is cheap: breadcrumbs are a strncpy into a static buffer, and the
// heartbeat runs once a second.
namespace Diag {

// Call once, immediately after the QApplication is constructed.
void install();

// A significant event worth seeing in a crash dump. Keep the text short.
void breadcrumb(const QString &what);

// A plain log line: goes to the console and the log file, not the ring buffer.
void note(const QString &line);

// Once-a-second state sample. Records memory footprint, and on iOS how much
// headroom is left before the OS kills the process for using too much - which
// is the difference between a memory kill and a genuine bug.
void heartbeat(int sceneItems, int level, int score, int fps);

// Longest frame seen since the last heartbeat; a stalled frame is what the iOS
// watchdog terminates for.
void noteFrameMs(int ms);

QString logPath();

} // namespace Diag

#endif
