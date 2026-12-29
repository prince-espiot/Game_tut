#include <QtTest>
#include <QStandardPaths>
#include <QDir>
#include <QSqlDatabase>

#include "accessibility.h"
#include "constants.h"
#include "haptics.h"
#include "highscorestore.h"

// Core, scene-free logic: persistence, daily rotation, medals, accessibility settings.
class CoreTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("StarBattleTests"));
        QCoreApplication::setApplicationName(QStringLiteral("StarBattleTests"));
        QStandardPaths::setTestModeEnabled(true);
        QSettings().clear();
        QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).removeRecursively();
    }

    void highScoresAreSortedAndLimited()
    {
        auto &store = HighScoreStore::instance();
        QCOMPARE(store.bestScore(), 0);
        store.addScore(QStringLiteral("Ada"), 120);
        store.addScore(QStringLiteral("Bo"), 300);
        store.addScore(QStringLiteral("Cy"), 120);
        store.addScore(QStringLiteral("Di"), 40);

        const auto top = store.topScores(3);
        QCOMPARE(top.size(), 3);
        QCOMPARE(top[0].name, QStringLiteral("Bo"));
        QCOMPARE(top[0].score, 300);
        // Equal scores keep insertion order (earlier run ranks first).
        QCOMPARE(top[1].name, QStringLiteral("Ada"));
        QCOMPARE(top[2].name, QStringLiteral("Cy"));
        QCOMPARE(store.bestScore(), 300);
    }

    void emptyNameBecomesPilot()
    {
        auto &store = HighScoreStore::instance();
        store.addScore(QString(), 9999);
        const auto top = store.topScores(1);
        QCOMPARE(top.size(), 1);
        QCOMPARE(top[0].name, QStringLiteral("Pilot"));
        QVERIFY(!top[0].createdAt.isEmpty());
    }

    void dailyRotationIsStableAndInRange()
    {
        const auto mod = GameConst::todaysMod();
        QVERIFY(int(mod) >= 0 && int(mod) < 3);
        QCOMPARE(GameConst::todaysMod(), mod);
        QVERIFY(!GameConst::dailyModName().isEmpty());
        const int target = GameConst::dailyScoreTarget();
        QVERIFY(target >= 32 && target <= 72);
    }

    void medalsPersistAndSummarise()
    {
        QCOMPARE(GameConst::medalsSummary(), QStringLiteral("No medals yet"));
        QVERIFY(!GameConst::medalUnlocked(GameConst::medalKeyCombo()));
        GameConst::persistMedal(GameConst::medalKeyCombo());
        QVERIFY(GameConst::medalUnlocked(GameConst::medalKeyCombo()));
        QVERIFY(GameConst::medalsSummary().contains(QStringLiteral("COMBO ACE")));
    }

    void reduceMotionPersists()
    {
        QVERIFY(!Access::reduceMotion());
        Access::setReduceMotion(true);
        QVERIFY(Access::reduceMotion());
        QVERIFY(QSettings().value(QStringLiteral("access/reduceMotion")).toBool());
        Access::setReduceMotion(false);
    }

    void hapticsSwitchPersistsAndCallsAreSafeOnDesktop()
    {
        Haptics::setEnabled(false);
        QVERIFY(!Haptics::enabled());
        Haptics::hit();
        Haptics::blocked();
        Haptics::pickup();
        Haptics::bossDown();
        Haptics::levelUp();
        Haptics::gameOver();
        Haptics::setEnabled(true);
        QVERIFY(Haptics::enabled());
    }

    void cleanupTestCase()
    {
        QSqlDatabase::removeDatabase(QStringLiteral("skyjet"));
        QSettings().clear();
    }
};

QTEST_MAIN(CoreTests)
#include "tst_core.moc"
