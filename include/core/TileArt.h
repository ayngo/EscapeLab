#ifndef TILEART_H
#define TILEART_H

#include <QPixmap>
#include <QString>

/**
 * @brief 贴图资源缓存。
 *
 * 地图块、门、角色等像素素材统一从 qrc 读取，并按路径缓存，
 * 避免每个物件重复解码同一张图片。返回空 QPixmap 时调用方
 * 回退到矢量绘制，保证素材缺失也不会黑屏。
 */
namespace TileArt {

QPixmap get(const QString &resourcePath);

/** 按棋盘格取地板贴图：even 为 true 取 A，否则取 B。 */
QPixmap floor(bool even);

/**
 * @brief 取 2x2 大件的分块贴图。
 *
 * 家具是 2x2 的，四格各贴一张完整图会看到 4 套重复的桌子。
 * 这里按象限取半张：0=左上 1=右上 2=左下 3=右下，四格拼成完整一套。
 */
QPixmap deskQuad(int quadrant);
QPixmap computerQuad(int quadrant);

// 地图与角色素材路径
QString wall();
QString floorA();
QString floorB();
QString desk();
QString computer();
QString door();
QString player();

} // namespace TileArt

#endif // TILEART_H