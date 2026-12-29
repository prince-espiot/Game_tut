#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QGuiApplication>
#include <QObject>
#include <QInputDevice>
#include <QPainter>
#include <QPixmap>
#include <QPixmapCache>
#include <QSettings>
#include <QString>
#include <QVariant>

namespace GameConst {
constexpr qreal DesignWidth = 600;
constexpr qreal DesignHeight = 800;
inline qreal SceneWidth = DesignWidth;
inline qreal SceneHeight = DesignHeight;
constexpr int MaxHealth = 5;
constexpr bool UnlimitedLives = false;
constexpr int BossEveryKills = 20;
constexpr int TickMs = 16;
constexpr int Level1Score = 10;
constexpr int Level2Score = 12;
constexpr int Level3Score = 15;
constexpr int CloneAssistMs = 10000;
// Escorts accumulate one per pickup, and each one is also a life (see
// Game::damagePlayer). The cap exists so the wing stays readable on screen and
// so the run cannot bank unlimited hits; raise it freely.
constexpr int CloneMax = 8;
// Escorts mirror the host's weapon, but their rate of fire is floored and the
// floor grows with the size of the wing. Eight escorts each matching the host's
// Overdrive cadence is ~700 bullets a second: unplayable, and quadratic work
// once every bullet scans the scene for collisions. A big wing is meant to buy
// survivability, not multiply damage.
constexpr int CloneFireFloorMs = 130;
constexpr int CloneFirePerEscortMs = 28;
constexpr int ComboWindowMs = 2200;
constexpr int InvulnMs = 800;
constexpr int ComboMedal = 20;
constexpr int EnemyFireDelayMs = 450;
constexpr int EnemyFireWindowMs = 2400;
constexpr int MissileShotGapMs = 280;
constexpr int MissileStartAmmo = 6;
constexpr int MissileMaxAmmo = 18;
constexpr int MissilePickupAmmo = 3;
constexpr int MissileDamage = 4;
constexpr qreal MissileBlastRadius = 118;
constexpr qreal MissileSpeed = 11.2;

// Impact freeze. A few frames of stopped time is what makes a hit register as
// a hit; without it every kill reads as the enemy quietly vanishing.
constexpr int HitStopKillMs = 32;
constexpr int HitStopBigMs = 58;
constexpr int HitStopHurtMs = 86;

// Overdrive. Grazing was worth a single point, which meant the riskiest thing
// in the game paid almost nothing. Grazes and kills now bank a burst that the
// player spends deliberately.
constexpr int OverdriveMax = 100;
constexpr int OverdriveGrazeGain = 7;
constexpr int OverdriveKillGain = 2;
constexpr int OverdriveMs = 4200;

// Late-game pressure. HP grew +1 per level forever, so by level 20 a basic
// enemy took 20 hits: the endgame got slower, not harder. HP growth is capped
// and the escalation comes from spawn rate and approach speed instead.
// All four are meant to be tuned.
constexpr int EnemyHpLevelCap = 5;
constexpr int SpawnIntervalFloorMs = 430;
constexpr qreal EnemySpeedPerLevel = 0.05;
constexpr qreal EnemySpeedMaxScale = 1.65;

// Renderer features I added but have never been able to verify on the iOS
// OpenGL ES paint engine, which is what the phone actually uses (the iOS build
// does define STAR_BATTLE_GL_VIEW and links QtOpenGLWidgets). Additive
// compositing and radial-gradient fills are the two things GLES is most likely
// to handle differently from the desktop raster engine, so on phones they start
// off and desktop keeps them.
//
// These exist to answer one question: flip them to true on the device, and if
// it crashes again the renderer is exonerated; leave them false and if it still
// crashes the renderer was never the problem. The startup log always records
// which were active, so any crash report says what it was running.
// Last-resort escape hatch: set true to run on Qt's raster paint engine instead
// of the OpenGL viewport. Raster is Qt's default and best-tested path, so if the
// GL engine keeps misbehaving on device this sidesteps it entirely at some cost
// in fill rate.
constexpr bool ForceRasterViewport = false;

#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
constexpr bool EnableAdditiveBlend = false;
constexpr bool EnableGlowFlash = false;
#else
constexpr bool EnableAdditiveBlend = true;
constexpr bool EnableGlowFlash = true;
#endif

enum class DailyMod { GoldRush, MeteorDay, AceHunt };

inline DailyMod todaysMod()
{
    return DailyMod(int(QDate::currentDate().toJulianDay() % 3));
}

inline QString dailyModName()
{
    switch (todaysMod()) {
    case DailyMod::GoldRush: return QStringLiteral("GOLD RUSH");
    case DailyMod::MeteorDay: return QStringLiteral("METEOR DAY");
    case DailyMod::AceHunt: return QStringLiteral("ACE HUNT");
    }
    return QStringLiteral("PATROL");
}

inline int dailyScoreTarget()
{
    return 32 + int(QDate::currentDate().toJulianDay() % 41);
}

inline QString medalKeyFlawless() { return QStringLiteral("flawless"); }
inline QString medalKeyCombo() { return QStringLiteral("combo20"); }
inline QString medalKeyDaily() { return QStringLiteral("daily"); }
inline QString medalKeyGold() { return QStringLiteral("gold"); }

inline bool medalUnlocked(const QString &id)
{
    return QSettings().value(QStringLiteral("medals/") + id, false).toBool();
}

inline void persistMedal(const QString &id)
{
    QSettings().setValue(QStringLiteral("medals/") + id, true);
}

inline QString medalsSummary()
{
    QStringList parts;
    if (medalUnlocked(medalKeyFlawless()))
        parts << QStringLiteral("IRON HEART");
    if (medalUnlocked(medalKeyCombo()))
        parts << QStringLiteral("COMBO ACE");
    if (medalUnlocked(medalKeyGold()))
        parts << QStringLiteral("GOLD HUNTER");
    if (medalUnlocked(medalKeyDaily()))
        parts << QStringLiteral("DAILY");
    return parts.isEmpty() ? QStringLiteral("No medals yet") : parts.join(QStringLiteral("  •  "));
}
}

inline bool usesTouchUi()
{
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    return true;
#else
    const auto devices = QInputDevice::devices();
    for (const QInputDevice *device : devices) {
        if (device->type() == QInputDevice::DeviceType::TouchScreen)
            return true;
    }
    return false;
#endif
}

inline QFont uiFont(int pointSize, QFont::Weight weight = QFont::DemiBold)
{
    QFont font;
    font.setFamilies({
        QStringLiteral("Avenir Next"),
        QStringLiteral("Helvetica Neue"),
        QStringLiteral("SF Pro Text"),
        QStringLiteral("Segoe UI"),
        QStringLiteral("Ubuntu"),
        QStringLiteral("Noto Sans"),
        QStringLiteral("Sans Serif"),
    });
    font.setPointSize(pointSize);
    font.setWeight(weight);
    font.setStyleStrategy(QFont::PreferAntialias);
    return font;
}

inline bool isPhoneBuild()
{
#if defined(Q_OS_IOS) || defined(Q_OS_ANDROID)
    return true;
#else
    return false;
#endif
}

inline void addReadableShadow(QGraphicsItem *item, qreal blur = 12)
{
    if (isPhoneBuild())
        return;
    auto *shadow = new QGraphicsDropShadowEffect;
    shadow->setBlurRadius(blur);
    shadow->setOffset(0, 2);
    shadow->setColor(QColor(0, 0, 0, 240));
    item->setGraphicsEffect(shadow);
}

inline qreal spriteDevicePixelRatio()
{
    auto *app = qobject_cast<QGuiApplication *>(QCoreApplication::instance());
    const qreal dpr = app ? app->devicePixelRatio() : 1.0;
    // Cap the ratio on phones. An iPhone reports 3, which makes every sprite
    // nine times the pixels of the 1x art for a difference nobody can see at
    // these sizes - and iOS terminates apps that hold that much pixmap memory.
    return qBound(1.0, dpr, isPhoneBuild() ? 2.0 : 3.0);
}

// Sprites are pre-scaled to their on-screen size, then the view's fitInView
// transform stretches them again to reach physical pixels. Baking the device
// pixel ratio into the pixmap means that last step has real detail to sample
// instead of inventing it. QGraphicsPixmapItem measures itself with
// QPixmap::deviceIndependentSize(), so boundingRect(), offsets, item
// positioning and collision shapes are all unchanged by this.
// Lasers, fire and sparks are light sources, so they should add to what is
// already on screen rather than paint over it. The view runs with
// DontSavePainterState, meaning Qt will not restore the painter between items,
// so the mode has to be put back by hand or every later item blends additively.
class AdditiveBlend
{
public:
    explicit AdditiveBlend(QPainter *painter)
        : p(painter), prev(painter->compositionMode())
    {
        if (GameConst::EnableAdditiveBlend)
            p->setCompositionMode(QPainter::CompositionMode_Plus);
    }
    ~AdditiveBlend()
    {
        if (GameConst::EnableAdditiveBlend)
            p->setCompositionMode(prev);
    }

    AdditiveBlend(const AdditiveBlend &) = delete;
    AdditiveBlend &operator=(const AdditiveBlend &) = delete;

private:
    QPainter *p;
    QPainter::CompositionMode prev;
};

inline QPixmap scaledPixmap(const QString &path, int width, int height)
{
    const qreal dpr = spriteDevicePixelRatio();
    // Bullets, sparks and debris build their sprite in the constructor, so this
    // used to re-decode the PNG out of the resource and rescale it for every
    // single instance - dozens of times a second while firing. QPixmapCache is
    // shared and size-limited, so repeats are free and the total is capped
    // (unlike a plain QHash, which can only ever grow).
    const QString key = QStringLiteral("sb|%1|%2x%3@%4")
                            .arg(path).arg(width).arg(height).arg(qRound(dpr * 100));
    QPixmap cached;
    if (QPixmapCache::find(key, &cached))
        return cached;

    QPixmap out = QPixmap(path).scaled(qRound(width * dpr), qRound(height * dpr),
                                       Qt::KeepAspectRatio, Qt::SmoothTransformation);
    out.setDevicePixelRatio(dpr);
    QPixmapCache::insert(key, out);
    return out;
}

inline QPixmap tintedPixmap(const QString &path, int width, int height, const QColor &tint)
{
    const QString key = QStringLiteral("sbt|%1|%2x%3|%4@%5")
                            .arg(path).arg(width).arg(height)
                            .arg(tint.rgba()).arg(qRound(spriteDevicePixelRatio() * 100));
    QPixmap tintCached;
    if (QPixmapCache::find(key, &tintCached))
        return tintCached;

    const QPixmap src = scaledPixmap(path, width, height);
    QPixmap out(src.size());
    out.setDevicePixelRatio(src.devicePixelRatio());
    out.fill(Qt::transparent);
    QPainter painter(&out);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(0, 0, src);
    painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
    // The painter works in device-independent coordinates once out carries a DPR.
    painter.fillRect(QRectF(QPointF(0, 0), out.deviceIndependentSize()), tint);
    painter.end();
    QPixmapCache::insert(key, out);
    return out;
}

// QObject + QGraphicsPixmapItem does not inherit QGraphicsObject, so
// dynamic_cast<QObject*>(QGraphicsItem*) fails and used to delete immediately.
constexpr int RetireObjRole = 65001;
constexpr int RetireFlagRole = 65002;

inline void bindRetireObject(QGraphicsItem *item, QObject *obj)
{
    if (item && obj)
        item->setData(RetireObjRole, QVariant::fromValue(obj));
}

inline void retireItem(QGraphicsItem *item)
{
    if (!item || item->data(RetireFlagRole).toBool())
        return;
    item->setData(RetireFlagRole, true);
    if (item->scene())
        item->scene()->removeItem(item);

    QObject *obj = item->toGraphicsObject();
    if (!obj)
        obj = item->data(RetireObjRole).value<QObject *>();
    if (obj)
        obj->deleteLater();
    else
        delete item;
}

#endif
