#ifndef ITEMART_H
#define ITEMART_H

#include <QColor>
#include <QPixmap>
#include <QString>

/**
 * @brief 道具图标绘制（成员 C，UI 优化）。
 *
 * 项目里没有道具贴图资源，所以统一用 QPainter 现画成图标：
 * 透明底 + 深蓝(#0F182A) 托板 + 金色(#F5D58A) 描边，
 * 保证地图上的道具和背包里的图标长得一模一样。
 *
 * 所有图形都按 64x64 的设计稿坐标绘制，输出时按 size 等比缩放，
 * 因此同一个图标既能画 26px 的背包小图标，也能画 40px 的地面道具。
 */
namespace ItemArt
{
/** 某道具的图标；未知 id 返回通用箱子图标。 */
QPixmap icon(const QString &itemId, int size);

/** 左上角背包图标（无托板，只画包体，便于叠在按钮底色上）。 */
QPixmap bagIcon(int size);

/** 终端交互设备图标（密码出口终端） */
QPixmap terminalIcon(int size);

/** 某道具的主色，供背包行、提示条取色用。 */
QColor accent(const QString &itemId);
}

#endif // ITEMART_H
