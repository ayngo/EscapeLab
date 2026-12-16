#include "entities/Portal.h"

#include <QPainter>
#include <QLinearGradient>

Portal::Portal(int gridCol, int gridRow, int tileSize, int mapCols, int mapRows,
               QChar doorChar,
               const PortalTarget &target, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, tileSize, tileSize, parent),
      m_gridCol(gridCol),
      m_gridRow(gridRow),
      m_tileSize(tileSize),
      m_mapCols(mapCols),
      m_mapRows(mapRows),
      m_doorChar(doorChar),
      m_target(target)
{
    setPos(gridCol * tileSize, gridRow * tileSize);
}

QChar Portal::doorChar() const
{
    return m_doorChar;
}

QString Portal::targetScene() const
{
    return m_target.targetScene;
}

QChar Portal::spawnChar() const
{
    return m_target.spawnChar;
}

QRectF Portal::triggerRect() const
{
    // 接近判定以原地图格为中心向四周多延伸半格，与门图绘制尺寸独立。
    const qreal margin = m_tileSize * 0.5;
    return mapRectToScene(rect()).adjusted(-margin, -margin, margin, margin);
}

QRectF Portal::boundingRect() const
{
    // 56x56 的门图向场景内侧展开，边缘门不会被视口裁掉。
    QRectF visual = rect().adjusted(-8, -8, 8, 8);
    if (m_gridCol == 0)
        visual.moveLeft(0);
    else if (m_gridCol == m_mapCols - 1)
        visual.moveRight(m_tileSize);
    if (m_gridRow == 0)
        visual.moveTop(0);
    else if (m_gridRow == m_mapRows - 1)
        visual.moveBottom(m_tileSize);
    return visual;
}

bool Portal::acceptsMovement(qreal vx, qreal vy, int mapCols, int mapRows) const
{
    // 落点紧挨着另一扇门时，只有主动朝门外走才会传送。
    if (m_gridCol == 0)
        return vx < 0;
    if (m_gridCol == mapCols - 1)
        return vx > 0;
    if (m_gridRow == 0)
        return vy < 0;
    if (m_gridRow == mapRows - 1)
        return vy > 0;
    return vx != 0 || vy != 0;
}

void Portal::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                   QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    const QRectF r = boundingRect();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // 加大的双开门：完整门框、两扇门板、上窗和圆形门把手。
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(15, 22, 27, 105));
    painter->drawRoundedRect(r.adjusted(2, 3, -1, 0), 4, 4);

    const QRectF frame = r.adjusted(1, 1, -2, -2);
    QLinearGradient framePaint(frame.topLeft(), frame.bottomRight());
    framePaint.setColorAt(0, QColor(209, 174, 118));
    framePaint.setColorAt(1, QColor(96, 60, 42));
    painter->setPen(QPen(QColor(57, 39, 35), 2));
    painter->setBrush(framePaint);
    painter->drawRoundedRect(frame, 3, 3);

    const QRectF leftDoor = frame.adjusted(5, 5, -frame.width() / 2 - 1, -5);
    const QRectF rightDoor = leftDoor.translated(leftDoor.width() + 2, 0);
    QLinearGradient wood(leftDoor.topLeft(), rightDoor.bottomRight());
    wood.setColorAt(0, QColor(177, 119, 73));
    wood.setColorAt(1, QColor(105, 63, 42));
    painter->setPen(QPen(QColor(72, 44, 33), 1.5));
    painter->setBrush(wood);
    painter->drawRect(leftDoor);
    painter->drawRect(rightDoor);

    for (const QRectF &leaf : {leftDoor, rightDoor}) {
        painter->setPen(QPen(QColor(55, 78, 84), 1));
        painter->setBrush(QColor(85, 151, 157));
        painter->drawRect(leaf.adjusted(3, 4, -3, -leaf.height() * 0.48));
        painter->setPen(QPen(QColor(215, 168, 105, 105), 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(leaf.adjusted(3, leaf.height() * 0.57, -3, -4));
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(244, 205, 119));
    painter->drawEllipse(QPointF(leftDoor.right() - 3, leftDoor.center().y() + 5), 2, 2);
    painter->drawEllipse(QPointF(rightDoor.left() + 3, rightDoor.center().y() + 5), 2, 2);
    painter->restore();
}
