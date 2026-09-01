#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <QPixmap>
#include <QString>

namespace GameConst {
constexpr qreal SceneWidth = 600;
constexpr qreal SceneHeight = 800;
constexpr int MaxHealth = 5;
constexpr int BossEveryKills = 20;
constexpr int TickMs = 16;
}

inline QPixmap scaledPixmap(const QString &path, int width, int height)
{
    return QPixmap(path).scaled(width, height, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

#endif
