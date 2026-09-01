#ifndef HIGHSCORESTORE_H
#define HIGHSCORESTORE_H

#include <QString>
#include <QVector>
#include <QDateTime>

struct HighScoreEntry {
    QString name;
    int score = 0;
    QString createdAt;
};

class HighScoreStore
{
public:
    static HighScoreStore &instance();

    bool init();
    void addScore(const QString &name, int score);
    QVector<HighScoreEntry> topScores(int limit = 10) const;
    int bestScore() const;

private:
    HighScoreStore() = default;
    bool ready = false;
};

#endif
