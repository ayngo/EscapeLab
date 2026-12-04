#include "entities/GameObject.h"

#include "core/TileArt.h"

#include <QPainter>

GameObject::GameObject(int gridCol, int gridRow, int tileSize, Type type,
                       QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, tileSize, tileSize, parent),
      m_type(type),
      m_gridCol(gridCol),
      m_gridRow(gridRow),
      m_tileSize(tileSize)
{
    setPos(gridCol * tileSize, gridRow * tileSize);
}

void GameObject::setEdgeMask(int mask)
{
    m_edgeMask = mask;
    update();
}

QRectF GameObject::logicalRect() const
{
    return QRectF(m_gridCol * m_tileSize, m_gridRow * m_tileSize,
                  m_tileSize, m_tileSize);
}

GameObject::Type GameObject::objectType() const
{
    return m_type;
}

bool GameObject::isSolid() const
{
    return true;
}

GameObject::Type GameObject::typeFromChar(QChar ch)
{
    if (ch == '#')
        return Wall;
    if (ch == 'T')
        return Table;
    if (ch == 'C')
        return Computer;
    return Decoration;
}

namespace {

/**
 * @brief 判断本块在 2x2 大件里的象限。
 *
 * 掩码位：1=上 2=右 4=下 8=左。
 * 只有"上下左右恰好各有一个同类邻居、且构成对角"时才是 2x2 成员，
 * 返回 0..3（左上/右上/左下/右下）；否则返回 -1，用整块贴图。
 */
int quadrantOf(int mask)
{
    const bool up = (mask & 1) != 0;
    const bool right = (mask & 2) != 0;
    const bool down = (mask & 4) != 0;
    const bool left = (mask & 8) != 0;

    if (right && down)
        return 0;
    if (left && down)
        return 1;
    if (up && right)
        return 2;
    if (up && left)
        return 3;

    return -1;
}

} // namespace

void GameObject::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                       QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    const QRectF r = rect();
    const int quad = (m_type == Table || m_type == Computer) ? quadrantOf(m_edgeMask) : -1;

    QPixmap pm;

    if (quad >= 0) {
        pm = (m_type == Table) ? TileArt::deskQuad(quad)
                               : TileArt::computerQuad(quad);
    }
    else {
        QString path;
        switch (m_type) {
        case Wall:
            path = TileArt::wall();
            break;
        case Table:
            path = TileArt::desk();
            break;
        case Computer:
            path = TileArt::computer();
            break;
        default:
            break;
        }

        if (!path.isEmpty())
            pm = TileArt::get(path);
    }

    if (!pm.isNull()) {
        painter->drawPixmap(r, pm, QRectF(pm.rect()));

        // 象限是同一张图切出来的，块与块之间不能再压暗，
        // 否则拼好的桌面会重新出现四道缝。
        if (quad >= 0)
            return;
    }
    else {
        QColor fill;
        QColor edge;
        switch (m_type) {
        case Wall:
            fill = QColor(58, 70, 92);
            edge = QColor(36, 44, 60);
            break;
        case Table:
            fill = QColor(150, 112, 78);
            edge = QColor(110, 78, 50);
            break;
        case Computer:
            fill = QColor(86, 110, 138);
            edge = QColor(56, 76, 100);
            break;
        default:
            fill = QColor(120, 120, 120);
            edge = QColor(90, 90, 90);
            break;
        }
        painter->fillRect(r, fill);
        painter->setPen(QPen(edge, 2));
        painter->drawRect(r.adjusted(1, 1, -1, -1));
        return;
    }

    // 只在外露的一侧压暗，使相邻同类块拼合为一整块家具/墙体
    const QColor sideShadow(6, 8, 16, 160);
    const QColor bottomShadow(0, 0, 0, 190);
    const QColor topLight(255, 255, 255, 26);
    const qreal side = 2.0;

    if (!(m_edgeMask & 1)) {
        painter->fillRect(QRectF(r.left(), r.top(), r.width(), side), sideShadow);
        painter->fillRect(QRectF(r.left(), r.top(), r.width(), 1), topLight);
    }
    if (!(m_edgeMask & 2))
        painter->fillRect(QRectF(r.right() - side, r.top(), side, r.height()),
                          sideShadow);
    if (!(m_edgeMask & 8))
        painter->fillRect(QRectF(r.left(), r.top(), side, r.height()), sideShadow);
    if (!(m_edgeMask & 4))
        painter->fillRect(QRectF(r.left(), r.bottom() - 3, r.width(), 3),
                          bottomShadow);
}
