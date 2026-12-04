#include "core/TileArt.h"

#include <QHash>

namespace {

QHash<QString, QPixmap> &cache()
{
    static QHash<QString, QPixmap> store;
    return store;
}

} // namespace

namespace TileArt {

QPixmap get(const QString &resourcePath)
{
    auto it = cache().find(resourcePath);
    if (it != cache().end())
        return it.value();

    QPixmap pm(resourcePath);
    cache().insert(resourcePath, pm);
    return pm;
}

QString wall()     { return QStringLiteral(":/assets/tiles/tile_wall.png"); }
QString floorA()   { return QStringLiteral(":/assets/tiles/tile_floor_a.png"); }
QString floorB()   { return QStringLiteral(":/assets/tiles/tile_floor_b.png"); }
QString desk()     { return QStringLiteral(":/assets/tiles/tile_desk.png"); }
QString computer() { return QStringLiteral(":/assets/tiles/tile_computer.png"); }
QString door()     { return QStringLiteral(":/assets/tiles/tile_door.png"); }
QString player()   { return QStringLiteral(":/assets/characters/player_idle.png"); }

QPixmap floor(bool even)
{
    return get(even ? floorA() : floorB());
}

namespace {

QString quadSuffix(int quadrant)
{
    switch (quadrant) {
    case 0:  return QStringLiteral("_tl");
    case 1:  return QStringLiteral("_tr");
    case 2:  return QStringLiteral("_bl");
    default: return QStringLiteral("_br");
    }
}

} // namespace

QPixmap deskQuad(int quadrant)
{
    return get(QStringLiteral(":/assets/tiles/tile_desk")
               + quadSuffix(quadrant) + QStringLiteral(".png"));
}

QPixmap computerQuad(int quadrant)
{
    return get(QStringLiteral(":/assets/tiles/tile_computer")
               + quadSuffix(quadrant) + QStringLiteral(".png"));
}

} // namespace TileArt