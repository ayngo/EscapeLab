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

void Terminal::setHintVisible(bool visible)
{
    if (m_hintVisible == visible)
        return;
    m_hintVisible = visible;
    update();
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

    // 走近时头顶浮一个「E」气泡，和 NPC 的可交互提示保持一致
    if (m_hintVisible) {
        const QRectF bubble(rect().center().x() - 11, -16, 22, 16);
        painter->setPen(QPen(QColor(60, 60, 70), 1));
        painter->setBrush(QColor(255, 248, 220));
        painter->drawRoundedRect(bubble, 6, 6);
        painter->setPen(QPen(QColor(60, 60, 70)));
        painter->drawText(bubble, Qt::AlignCenter, QStringLiteral("E"));
    }
}
