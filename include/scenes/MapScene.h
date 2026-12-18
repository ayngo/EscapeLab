
#ifndef MAPSCENE_H
#define MAPSCENE_H

#include <QGraphicsView>
#include <QHash>
#include <QPointF>
#include <QSet>
#include <QPixmap>

#include "core/MapData.h"

class Player;
class Portal;
class Npc;
class PickupItem;
class DialogueWidget;
class InventoryPanel;
class ToastTip;
class Terminal;
class PasswordPanel;
class EndingPanel;
class GuideOverlay;
class QGraphicsScene;
class QTimer;
class QResizeEvent;

class MapScene : public QGraphicsView
{
    Q_OBJECT

public:
    explicit MapScene(
        const MapConfig &config,
        QWidget *parent = nullptr
        );

    QString sceneId() const;
    QString displayName() const;

    void placePlayer(QChar spawnChar = QChar('P'));

    // 对话系统接口
    void attachDialogueWidget(DialogueWidget *widget);
    void setDialogueActive(bool active);

    /**
     * @brief 传送门切到本场景后调用（成员 C）：标记本页为当前显示页，
     * 清掉跨场景残留的按键与对话/面板激活态，并把焦点收回本视图。
     * 配合 onLeft()，让未显示的旧页 loop() 不再自行触发传送门，
     * 避免两页之间反复横跳。
     */
    void onEntered();

    /**
     * @brief 传送门离开本场景时调用（成员 C）：标记本页为非显示页，
     * 旧页 loop() 据此跳过传送门/拾取/交互判定，防止旧页玩家仍压门
     * 而被重复传送。
     */
    void onLeft();

    /**
     * @brief 重新开始时清理本场景内部的一次性状态（成员 C）。
     * 隐藏结局面板、复位结局标志，收起密码/对话遮罩，
     * 移除喂猪后落地的隐藏记录，并把玩家放回本场景起点。
     */
    void resetForRestart();

    /**
     * @brief 弹出开局引导（成员 C）。
     *
     * 只在本次运行的第一次开局时出现，从结局重新开始不会再打断玩家；
     * 具体是否真的弹出由 GuideOverlay 内部的一次性标志决定。
     */
    void showOpeningGuide();

signals:
    void portalRequested(
        const QString &targetScene,
        QChar spawnChar
        );

    void npcInteractRequested(const QString &npcId);

    /** 转发结局面板的「重新开始」请求（成员 C）。 */
    void restartRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

    void drawBackground(
        QPainter *painter,
        const QRectF &rect
        ) override;

    /** 叠加层：场景名标签与切场景时的淡入遮罩。 */
    void drawForeground(
        QPainter *painter,
        const QRectF &rect
        ) override;

    void resizeEvent(QResizeEvent *event) override;

private slots:
    void loop();

private:
    void buildWorld();

    /**
     * @brief 计算每个固体块的四邻接同类掩码。
     *
     * 只在外露的一侧压暗，2x2 的课桌/电脑才会拼成一整块家具，
     * 而不是四个各自带边框的小方块。
     */
    void computeEdgeMasks();

    QList<QRectF> solidRects() const;
    void updateProximityHints();
    void tryInteract();
    void autoPickup();

    /** 根据 GameState 重算顶部「当前目标」，文本变化时闪一下高亮。 */
    void refreshObjective();

    /**
     * @brief 检查某扇门能否通行（成员 C 的门禁判定）。
     * @return true 放行（可传送）；false 拦住（已弹提示，不传送）。
     */
    bool tryDoor(Portal *portal);

    /** 走近终端按 E：打开密码面板（成员 C）。 */
    void tryTerminal();
    /** 密码正确后：标记系统已修复并提示。 */
    void onSystemRepaired();

    /** 走近猪按 F：投喂饼干（成员 C，独立于对话，不改动成员 B 逻辑）。 */
    void tryFeedPig();

    /** 按 R：查看背包里的隐藏实验记录（成员 C）。 */
    void tryReadRecord();

    /** 出口场景踩终点 S：判定结局并弹出结局面板（成员 C，第四阶段）。 */
    void tryExitEnding();

    /**
     * @brief 按 H 或长时间没进展时，弹一条"下一步该做什么"的提示（成员 C）。
     */
    void tryHint();

    static QString npcIdFromChar(QChar ch);

    MapConfig m_config;
    QPixmap m_background;

    QGraphicsScene *m_scene;
    Player *m_player;

    QList<Portal *> m_portals;
    QList<Npc *> m_npcs;
    QList<PickupItem *> m_items;

    // 常驻道具的出生模板（成员 C）：buildWorld 首次生成时记录，
    // 供 resetForRestart() 在重开后把被捡走的常驻道具重新放回原位。
    struct SpawnItem {
        QString itemId;
        int col;
        int row;
    };
    QList<SpawnItem> m_spawnItems;

    QHash<QChar, QPoint> m_spawns;

    QTimer *m_timer;
    QSet<int> m_pressedKeys;

    // 本场景是否为当前 QStackedWidget 显示页（成员 C）。
    // 所有场景的 loop() 并行运行，旧页必须据此跳过传送门等判定，
    // 否则旧页玩家仍站在门上会被重复触发，造成两页来回闪。
    bool m_activePage = false;

    qreal m_lastFrameMs;
    int m_portalCooldown = 0;

    // 切场景淡入遮罩进度：1 全黑 -> 0 完全显示
    qreal m_fade = 1.0;

    // 对话系统
    DialogueWidget *m_dialogueWidget = nullptr;
    bool m_dialogueActive = false;

    // 背包面板
    InventoryPanel *m_inventoryPanel = nullptr;

    // 屏幕提示条（成员 C）
    ToastTip *m_toast = nullptr;
    int m_doorHintCooldown = 0;
    int m_feedCooldown = 0;

    // 系统修复终端 + 密码面板（成员 C）
    Terminal *m_terminal = nullptr;
    PasswordPanel *m_passwordPanel = nullptr;
    bool m_passwordOpen = false;

    // 喂猪后落地生成的隐藏记录（成员 C，第三阶段）
    PickupItem *m_recordItem = nullptr;

    // 结局面板（成员 C，第四阶段）
    EndingPanel *m_endingPanel = nullptr;
    bool m_endingShown = false;

    // 开局引导（成员 C，UI 优化）：全屏三页卡片，只在首次开局出现
    GuideOverlay *m_guide = nullptr;

    // 卡关检测（成员 C，UI 优化）：玩家位置长时间不变就主动给提示
    QPointF m_lastIdlePos;
    qreal m_idleSeconds = 0.0;
    int m_hintShown = 0;

    // —— 界面提示层（UI 优化）——
    // 顶部常驻目标文案：进度一变就换一句，玩家不用按 H 也知道下一步
    QString m_objectiveText;
    // 目标文案刚变化时的高亮进度：1 -> 0 渐隐，让更新被注意到又不刺眼
    qreal m_objectiveGlow = 0.0;

    // 每张地图本次运行只弹一次进场景介绍（教室交给开局引导）
    QSet<QString> m_introShown;

    // 靠近猪/终端时的情境提示只弹一次，离开范围后复位
    bool m_pigHintShown = false;
    bool m_terminalHintShown = false;
};

#endif
