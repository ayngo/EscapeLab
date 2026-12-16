#include "entities/GameObject.h"

#include "core/TileArt.h"

#include <QLinearGradient>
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

// 80x80 的俯瞰家具模板。每个地图格只绘制自己对应的区域，
// 因此相邻四格会拼成一张完整的桌子/电脑台，不会出现重复的图案和接缝。
void drawFurniture(QPainter *p, bool computer)
{
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(Qt::NoPen);

    p->setBrush(QColor(28, 39, 48, 58));
    p->drawRoundedRect(QRectF(6, 10, 69, 65), 8, 8);

    // 桌前的椅子，保留足够的俯瞰轮廓。
    p->setBrush(QColor(45, 58, 67));
    p->drawRoundedRect(QRectF(25, 55, 30, 20), 5, 5);
    p->setBrush(computer ? QColor(66, 91, 105) : QColor(119, 80, 55));
    p->drawRoundedRect(QRectF(28, 59, 24, 12), 4, 4);
    p->setPen(QPen(QColor(222, 235, 236, 85), 1));
    p->drawLine(QPointF(30, 61), QPointF(50, 61));

    // 桌沿和台面使用同一套光源方向，与场景的俯瞰地板保持一致。
    p->setPen(Qt::NoPen);
    p->setBrush(computer ? QColor(54, 72, 84) : QColor(105, 64, 39));
    p->drawRoundedRect(QRectF(5, 7, 70, 57), 6, 6);

    QLinearGradient surface(0, 9, 0, 59);
    if (computer) {
        surface.setColorAt(0, QColor(194, 210, 216));
        surface.setColorAt(0.55, QColor(151, 176, 187));
        surface.setColorAt(1, QColor(103, 135, 149));
    } else {
        surface.setColorAt(0, QColor(223, 177, 120));
        surface.setColorAt(0.58, QColor(188, 132, 78));
        surface.setColorAt(1, QColor(144, 89, 49));
    }
    p->setPen(QPen(computer ? QColor(78, 112, 125) : QColor(122, 73, 41), 1.5));
    p->setBrush(surface);
    p->drawRoundedRect(QRectF(7, 8, 66, 52), 5, 5);

    p->setPen(QPen(QColor(255, 248, 226, computer ? 100 : 80), 1));
    p->drawLine(QPointF(12, 12), QPointF(68, 12));

    if (computer) {
        // 显示器、底座、键盘和鼠标；屏幕冷光凸显实验室用途。
        p->setPen(QPen(QColor(35, 52, 63), 2));
        p->setBrush(QColor(31, 45, 57));
        p->drawRoundedRect(QRectF(16, 13, 42, 27), 3, 3);
        QLinearGradient screen(18, 16, 55, 37);
        screen.setColorAt(0, QColor(41, 105, 122));
        screen.setColorAt(1, QColor(11, 37, 59));
        p->setPen(Qt::NoPen);
        p->setBrush(screen);
        p->drawRoundedRect(QRectF(19, 16, 36, 20), 1, 1);
        p->setPen(QPen(QColor(132, 239, 216, 145), 1));
        p->drawLine(QPointF(24, 23), QPointF(39, 23));
        p->drawLine(QPointF(24, 27), QPointF(46, 27));
        p->drawLine(QPointF(24, 31), QPointF(35, 31));
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(66, 80, 89));
        p->drawRect(QRectF(34, 40, 7, 4));
        p->drawRoundedRect(QRectF(27, 44, 21, 3), 1, 1);
        p->setBrush(QColor(46, 62, 70));
        p->drawRoundedRect(QRectF(22, 50, 34, 7), 2, 2);
        p->setPen(QPen(QColor(181, 202, 207, 140), 0.7));
        for (int x = 26; x < 54; x += 5)
            p->drawLine(QPointF(x, 53), QPointF(x + 2, 53));
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(37, 57, 66));
        p->drawEllipse(QRectF(59, 48, 5, 8));
        p->setBrush(QColor(92, 219, 209));
        p->drawEllipse(QRectF(62, 17, 3, 3));
    } else {
        // 纸本、笔和文件夹，让课桌从俯瞰角度一眼可辨。
        p->setPen(QPen(QColor(160, 146, 120), 1));
        p->setBrush(QColor(246, 239, 219));
        p->drawRoundedRect(QRectF(15, 17, 25, 31), 2, 2);
        p->setPen(QPen(QColor(114, 149, 164, 115), 1));
        for (int y = 24; y <= 42; y += 5)
            p->drawLine(QPointF(20, y), QPointF(35, y));
        p->setPen(QPen(QColor(35, 65, 86), 2.3));
        p->drawLine(QPointF(43, 22), QPointF(46, 43));
        p->setPen(Qt::NoPen);
        p->setBrush(QColor(54, 106, 139));
        p->drawRoundedRect(QRectF(52, 18, 14, 27), 1.5, 1.5);
        p->setBrush(QColor(122, 180, 197));
        p->drawRect(QRectF(54, 20, 10, 2));
        p->setPen(QPen(QColor(115, 66, 36, 90), 1));
        p->drawLine(QPointF(11, 52), QPointF(68, 52));
    }
}

} // namespace

void GameObject::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                       QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    const QRectF r = rect();
    if (m_type == Table || m_type == Computer) {
        const int quad = quadrantOf(m_edgeMask);
        int wide = 1;
        int tall = 1;
        int pieceCol = 0;
        int pieceRow = 0;
        if (quad >= 0) {
            wide = tall = 2;
            pieceCol = quad % 2;
            pieceRow = quad / 2;
        } else if ((m_edgeMask & 1) != (m_edgeMask & 4)
                   && !(m_edgeMask & 2) && !(m_edgeMask & 8)) {
            tall = 2;
            pieceRow = (m_edgeMask & 1) ? 1 : 0;
        }

        painter->save();
        painter->setClipRect(r);
        painter->translate(-pieceCol * m_tileSize, -pieceRow * m_tileSize);
        painter->scale(wide * m_tileSize / 80.0,
                       tall * m_tileSize / 80.0);
        drawFurniture(painter, m_type == Computer);
        painter->restore();
        return;
    }

    const QPixmap pm = m_type == Wall ? TileArt::get(TileArt::wall()) : QPixmap();
    if (!pm.isNull())
        painter->drawPixmap(r, pm, QRectF(pm.rect()));
    else
        painter->fillRect(r, QColor(58, 70, 92));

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
