#include "highscorestore.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QDateTime>

HighScoreStore &HighScoreStore::instance()
{
    static HighScoreStore store;
    return store;
}

bool HighScoreStore::init()
{
    if (ready)
        return true;

    const QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dirPath);
    const QString dbPath = dirPath + QStringLiteral("/skyjet.db");

    QSqlDatabase db = QSqlDatabase::database(QStringLiteral("skyjet"));
    if (!db.isValid()) {
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("skyjet"));
        db.setDatabaseName(dbPath);
    }

    if (!db.open()) {
        qWarning() << "Failed to open high score database:" << db.lastError().text();
        return false;
    }

    QSqlQuery query(db);
    const bool ok = query.exec(QStringLiteral(
        "CREATE TABLE IF NOT EXISTS high_scores ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "score INTEGER NOT NULL,"
        "created_at TEXT NOT NULL)"));
    if (!ok) {
        qWarning() << "Failed to create high_scores table:" << query.lastError().text();
        return false;
    }

    ready = true;
    return true;
}

void HighScoreStore::addScore(const QString &name, int score)
{
    if (!init())
        return;

    QSqlQuery query(QSqlDatabase::database(QStringLiteral("skyjet")));
    query.prepare(QStringLiteral(
        "INSERT INTO high_scores (name, score, created_at) VALUES (:name, :score, :created_at)"));
    query.bindValue(QStringLiteral(":name"), name.isEmpty() ? QStringLiteral("Pilot") : name);
    query.bindValue(QStringLiteral(":score"), score);
    query.bindValue(QStringLiteral(":created_at"),
                    QDateTime::currentDateTime().toString(Qt::ISODate));
    if (!query.exec())
        qWarning() << "Failed to insert high score:" << query.lastError().text();
}

QVector<HighScoreEntry> HighScoreStore::topScores(int limit) const
{
    QVector<HighScoreEntry> results;
    if (!const_cast<HighScoreStore *>(this)->init())
        return results;

    QSqlQuery query(QSqlDatabase::database(QStringLiteral("skyjet")));
    query.prepare(QStringLiteral(
        "SELECT name, score, created_at FROM high_scores ORDER BY score DESC, id ASC LIMIT :limit"));
    query.bindValue(QStringLiteral(":limit"), limit);
    if (!query.exec())
        return results;

    while (query.next()) {
        HighScoreEntry entry;
        entry.name = query.value(0).toString();
        entry.score = query.value(1).toInt();
        entry.createdAt = query.value(2).toString();
        results.push_back(entry);
    }
    return results;
}

int HighScoreStore::bestScore() const
{
    const auto scores = topScores(1);
    return scores.isEmpty() ? 0 : scores.first().score;
}
