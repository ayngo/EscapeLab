#ifndef INVENTORYPANEL_H
#define INVENTORYPANEL_H

#include <QWidget>
#include <QList>

class QLabel;
class QProgressBar;

/**
 * @brief 背包（成员 C）。
 *
 * 平时只在视口左上角显示一个小小的手绘背包图标（带物品数量角标），
 * 不遮挡游戏画面。按 Tab（或点图标）弹出/收起物品列表。
 * 监听 GameState::itemChanged()，背包一变就自动刷新。
 *
 * UI 优化版：图标不再用文字"背包"，列表每行改为「道具图标 + 名称」，
 * 图标统一由 ItemArt 绘制，与地面上的道具外观一致；
 * 鼠标悬停到某条道具上时，弹出该道具的用途与使用方法。
 */
class InventoryPanel : public QWidget
{
    Q_OBJECT

public:
    explicit InventoryPanel(QWidget *parent = nullptr);

    /** 手动刷新一次背包内容（初始化时调用）。 */
    void refresh();
    void refreshAchievements();
    void refreshAffinity();

    /** 切换物品列表的显示/隐藏（按 Tab 时调用）。 */
    void toggleList();
    void toggleAchievements();
    void toggleAffinity();

    /** 把道具 id 翻译成中文名称，未知 id 原样显示。 */
    static QString itemName(const QString &itemId);

    static QString pickupTip(const QString &itemId);

signals:
    /** 左上角重启按钮：清空成就并开始新的一局。 */
    void resetProgressRequested();
    /** 捡到道具时那句"怎么用"的短语；无特殊用法时返回空串。 */


protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QLabel *m_icon;      // 左上角小背包图标（可点击）
    QLabel *m_badge;     // 物品数量角标
    QLabel *m_achievementIcon;
    QLabel *m_affinityIcon;
    QLabel *m_restartIcon;
    QWidget *m_popup;    // 弹出的物品列表
    QWidget *m_achievementPopup;
    QWidget *m_achievementList;
    QWidget *m_affinityPopup;
    QList<QProgressBar *> m_affinityBars;
    QList<QLabel *> m_affinityValues;
    QLabel *m_title;     // 列表标题（显示件数）
    QWidget *m_listBox;  // 列表项容器（每行一个可悬停条目）
    QLabel *m_tip;       // 悬停时显示用途/用法的提示气泡
    QLabel *m_footer;    // 底部一句"现在能拿它做什么"的动态提示
    bool m_open = false;
    bool m_achievementsOpen = false;
    bool m_affinityOpen = false;

    void updatePopupGeometry();

    /** 返回某道具的"用途 + 使用方法"说明文本。 */
    static QString itemTip(const QString &itemId);
};

#endif // INVENTORYPANEL_H