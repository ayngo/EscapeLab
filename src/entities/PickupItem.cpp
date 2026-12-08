#include "entities/PickupItem.h"

#include "core/ItemArt.h"

#include <QPainter>

PickupItem::PickupItem(const QString &itemId, int gridCol, int gridRow,
                       int tileSize, QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, tileSize, tileSize, parent),
      m_itemId(itemId),
      m_gridCol(gridCol),
      m_gridRow(gridRow),
      m_tileSize(tileSize)
{
    setPos(gridCol * tileSize, gridRow * tileSize);
}

QString PickupItem::itemId() const
{
    return m_itemId;
}

QRectF PickupItem::logicalRect() const
{
    return QRectF(m_gridCol * m_tileSize, m_gridRow * m_tileSize,
                  m_tileSize, m_tileSize);
}

void PickupItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                       QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    const qreal ts = rect().width();

    // 地面光晕：让道具在暗色地板上一眼能看见
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(245, 213, 138, 45));
    painter->drawEllipse(
        QPointF(rect().center().x(), rect().bottom() - ts * 0.16),
        ts * 0.34,
        ts * 0.15
        );

    // 图标本体：统一由 ItemArt 绘制，和背包里的图标完全一致
    const int iconSize = static_cast<int>(ts * 0.80);
    const QPixmap pm = ItemArt::icon(m_itemId, iconSize);

    const QRectF target(
        rect().center().x() - iconSize / 2.0,
        rect().center().y() - iconSize / 2.0 - ts * 0.06,
        iconSize,
        iconSize
        );

    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
    painter->drawPixmap(target, pm, QRectF(pm.rect()));
}
