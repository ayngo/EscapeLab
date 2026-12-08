#include "core/ItemArt.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>

namespace {

// 与 InventoryPanel / ToastTip / EndingPanel 一致的配色
const QColor kDeep(15, 24, 42);
const QColor kGold(245, 213, 138);

// 统一托板：半透明深蓝底 + 细描边，保证图标在浅色地板上也看得清
void drawPlate(QPainter &p)
{
    p.setPen(QPen(QColor(145, 169, 200, 110), 1.6));
    p.setBrush(QColor(kDeep.red(), kDeep.green(), kDeep.blue(), 100));
    p.drawRoundedRect(QRectF(3, 3, 58, 58), 13, 13);
}

// 门禁卡：金色卡片 + 磁条 + 芯片
void drawKeyCard(QPainter &p)
{
    QLinearGradient g(8, 20, 56, 46);
    g.setColorAt(0.0, QColor(250, 230, 170));
    g.setColorAt(1.0, QColor(206, 168, 84));

    p.setPen(QPen(QColor(132, 104, 30), 2.2));
    p.setBrush(g);
    p.drawRoundedRect(QRectF(8, 20, 48, 26), 5, 5);

    // 磁条
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(96, 74, 24, 190));
    p.drawRect(QRectF(8, 26, 48, 6));

    // 芯片
    p.setPen(QPen(QColor(120, 88, 20), 1.4));
    p.setBrush(QColor(234, 200, 118));
    p.drawRoundedRect(QRectF(14, 35, 12, 9), 2, 2);

    // 卡号短线
    p.setPen(QPen(QColor(120, 92, 30, 200), 2));
    p.drawLine(QPointF(31, 37), QPointF(50, 37));
    p.drawLine(QPointF(31, 42), QPointF(45, 42));
}

// 饼干：烤黄的圆饼 + 巧克力豆
void drawCookie(QPainter &p)
{
    QLinearGradient g(14, 14, 50, 50);
    g.setColorAt(0.0, QColor(228, 176, 112));
    g.setColorAt(1.0, QColor(182, 119, 60));

    p.setPen(QPen(QColor(118, 74, 30), 2.2));
    p.setBrush(g);
    p.drawEllipse(QPointF(32, 32), 19, 19);

    // 高光
    p.setPen(QPen(QColor(255, 238, 204, 110), 2));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(17, 17, 30, 30), 40 * 16, 80 * 16);

    // 巧克力豆
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(84, 50, 22));
    p.drawEllipse(QPointF(25, 26), 2.6, 2.6);
    p.drawEllipse(QPointF(39, 28), 2.4, 2.4);
    p.drawEllipse(QPointF(33, 33), 2.2, 2.2);
    p.drawEllipse(QPointF(27, 39), 2.4, 2.4);
    p.drawEllipse(QPointF(40, 40), 2.6, 2.6);
}

// 密码纸条：米白纸 + 折角 + 一段极简代码行
void drawNote(QPainter &p)
{
    p.setPen(QPen(QColor(176, 164, 128), 2));
    p.setBrush(QColor(243, 238, 220));
    p.drawRoundedRect(QRectF(13, 8, 38, 48), 3, 3);

    // 右上折角
    QPainterPath fold;
    fold.moveTo(42, 8);
    fold.lineTo(51, 8);
    fold.lineTo(51, 17);
    fold.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(212, 204, 178));
    p.drawPath(fold);

    // 标题条
    p.setBrush(QColor(107, 96, 66));
    p.drawRoundedRect(QRectF(18, 14, 24, 4), 2, 2);

    // 代码行：看起来像一段 for 循环
    p.setPen(QPen(QColor(124, 138, 160), 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(18, 24), QPointF(45, 24));
    p.drawLine(QPointF(24, 30), QPointF(48, 30));
    p.drawLine(QPointF(24, 36), QPointF(48, 36));
    p.drawLine(QPointF(18, 42), QPointF(45, 42));
}

// 隐藏记录：蓝灰文件 + 折角 + 金色印章
void drawRecord(QPainter &p)
{
    QLinearGradient g(14, 8, 50, 56);
    g.setColorAt(0.0, QColor(116, 142, 174));
    g.setColorAt(1.0, QColor(72, 98, 130));

    p.setPen(QPen(QColor(44, 62, 84), 2.2));
    p.setBrush(g);
    p.drawRoundedRect(QRectF(13, 7, 38, 50), 3, 3);

    QPainterPath fold;
    fold.moveTo(42, 7);
    fold.lineTo(51, 7);
    fold.lineTo(51, 16);
    fold.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(58, 78, 104));
    p.drawPath(fold);

    // 文字行
    p.setPen(QPen(QColor(200, 214, 230), 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(19, 18), QPointF(45, 18));
    p.drawLine(QPointF(19, 24), QPointF(45, 24));
    p.drawLine(QPointF(19, 30), QPointF(38, 30));

    // 金色印章
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(kGold.red(), kGold.green(), kGold.blue(), 220));
    p.drawEllipse(QPointF(41, 46), 6.5, 6.5);
    p.setBrush(QColor(90, 70, 20));
    p.drawEllipse(QPointF(41, 46), 2.4, 2.4);
}

// 密码终端
void drawTerminal(QPainter &p)
{
    QLinearGradient casing(12, 10, 52, 54);
    casing.setColorAt(0.0, QColor(60, 82, 115));
    casing.setColorAt(1.0, QColor(24, 36, 58));
    p.setPen(QPen(QColor(145, 169, 200), 2.2));
    p.setBrush(casing);
    p.drawRoundedRect(QRectF(10, 10, 44, 44), 6, 6);

    // 屏幕
    p.setBrush(QColor(13, 20, 36));
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(15, 15, 34, 24), 3, 3);

    // 光标横线
    p.setPen(QPen(kGold, 2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(20, 27), QPointF(44, 27));

    // 下方按键条
    p.setBrush(QColor(34, 50, 78));
    p.drawRoundedRect(QRectF(16, 42, 32, 8), 2, 2);
}

// 通用道具：灰蓝小箱子
void drawGeneric(QPainter &p)
{
    p.setPen(QPen(QColor(95, 107, 124), 2.2));
    p.setBrush(QColor(154, 166, 184));
    p.drawRoundedRect(QRectF(16, 16, 32, 32), 5, 5);

    p.setPen(QPen(QColor(95, 107, 124), 2));
    p.drawLine(QPointF(16, 30), QPointF(48, 30));
    p.setBrush(QColor(kGold));
    p.setPen(Qt::NoPen);
    p.drawRect(QRectF(29, 26, 6, 8));
}

} // namespace

QPixmap ItemArt::icon(const QString &itemId, int size)
{
    if (size <= 0)
        size = 48;

    QPixmap pm(size, size);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 按 64x64 设计稿绘制，再整体缩放到目标尺寸
    p.scale(size / 64.0, size / 64.0);

    drawPlate(p);

    if (itemId == QStringLiteral("key_classroom"))
        drawKeyCard(p);
    else if (itemId == QStringLiteral("cookie"))
        drawCookie(p);
    else if (itemId == QStringLiteral("lab_password_note"))
        drawNote(p);
    else if (itemId == QStringLiteral("hidden_record"))
        drawRecord(p);
    else if (itemId == QStringLiteral("terminal"))
        drawTerminal(p);
    else
        drawGeneric(p);

    p.end();
    return pm;
}

QPixmap ItemArt::bagIcon(int size)
{
    if (size <= 0)
        size = 28;

    QPixmap pm(size, size);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(size / 64.0, size / 64.0);

    // 提手
    p.setPen(QPen(kGold, 3.4, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(21, 11, 22, 20), 0, 180 * 16);

    // 包体
    QLinearGradient body(12, 22, 52, 54);
    body.setColorAt(0.0, QColor(46, 66, 100));
    body.setColorAt(1.0, QColor(22, 34, 56));
    p.setPen(QPen(kGold, 2.4));
    p.setBrush(body);
    p.drawRoundedRect(QRectF(12, 22, 40, 32), 9, 9);

    // 前袋
    p.setPen(QPen(QColor(145, 169, 200), 2));
    p.setBrush(QColor(30, 44, 70));
    p.drawRoundedRect(QRectF(19, 34, 26, 15), 5, 5);

    // 搭扣
    p.setPen(Qt::NoPen);
    p.setBrush(kGold);
    p.drawEllipse(QPointF(32, 34.5), 2.6, 2.6);

    p.end();
    return pm;
}

QPixmap ItemArt::terminalIcon(int size)
{
    if (size <= 0)
        size = 48;

    QPixmap pm(size, size);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.scale(size / 64.0, size / 64.0);

    drawPlate(p);
    drawTerminal(p);

    p.end();
    return pm;
}

QColor ItemArt::accent(const QString &itemId)
{
    if (itemId == QStringLiteral("key_classroom"))
        return kGold;
    if (itemId == QStringLiteral("cookie"))
        return QColor(224, 168, 104);
    if (itemId == QStringLiteral("lab_password_note"))
        return QColor(230, 224, 204);
    if (itemId == QStringLiteral("hidden_record"))
        return QColor(127, 160, 196);
    if (itemId == QStringLiteral("terminal"))
        return QColor(100, 150, 210);

    return QColor(184, 194, 208);
}
