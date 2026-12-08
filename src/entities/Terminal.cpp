#include "entities/Terminal.h"
#include "core/ItemArt.h"

#include <QFont>
#include <QPainter>

Terminal::Terminal(int gridCol, int gridRow, int tileSize,
                   QGraphicsItem *parent)
    : QGraphicsRectItem(0, 0, tileSize, tileSize, parent),
    m_gridCol(gridCol),
    m_gridRow(gridRow),
    m_tileSize(tileSize)
{
    setPos(gridCol * tileSize, gridRow * tileSize);
}

QRectF Terminal::logicalRect() const
{
    return QRectF(m_gridCol * m_tileSize, m_gridRow * m_tileSize,
                  m_tileSize, m_tileSize);
}

void Terminal::paint(QPainter *painter, const QStyleOptionGraphicsItem *option,
                     QWidget *widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    QPixmap icon = ItemArt::icon(QStringLiteral("terminal"), m_tileSize);
    painter->drawPixmap(rect(), icon, icon.rect());

    QRectF textArea = rect().adjusted(m_tileSize * 0.22,
                                      m_tileSize * 0.22,
                                      -m_tileSize * 0.22,
                                      -m_tileSize * 0.43);
    painter->setPen(QColor(255, 220, 140));
    painter->setFont(QFont(QStringLiteral("Microsoft YaHei"), 7));
    painter->drawText(textArea, Qt::AlignCenter, QStringLiteral("终端"));
}
