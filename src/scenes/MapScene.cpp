
#include "Dialogue/DialogueWidget.h"
#include "ui/InventoryPanel.h"
#include "ui/ToastTip.h"
#include "ui/PasswordPanel.h"
#include "ui/EndingPanel.h"
#include "ui/GuideOverlay.h"
#include "core/EndingJudge.h"
#include "core/HintAdvisor.h"
#include "entities/Terminal.h"
#include <QResizeEvent>

#include "scenes/MapScene.h"

#include "core/GameState.h"
#include "core/AudioManager.h"
#include "core/TileArt.h"
#include "entities/Player.h"
#include "entities/Portal.h"
#include "entities/Npc.h"
#include "entities/GameObject.h"
#include "entities/PickupItem.h"

#include <QDebug>

#include <QElapsedTimer>
#include <QFontMetricsF>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QLineF>
#include <QPainter>
#include <QRadialGradient>
#include <QTimer>
#include <QtMath>

namespace {
QElapsedTimer g_clock;
}

MapScene::MapScene(const MapConfig &config, QWidget *parent)
    : QGraphicsView(parent),
    m_config(config),
    m_scene(new QGraphicsScene(this)),
    m_player(nullptr),
    m_timer(new QTimer(this)),
    m_lastFrameMs(0.0)
{
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);

    buildWorld();

    const QRectF sr = m_scene->sceneRect();
    setMinimumSize(static_cast<int>(sr.width()), static_cast<int>(sr.height()));

    if (!g_clock.isValid())
        g_clock.start();

    connect(m_timer, &QTimer::timeout, this, &MapScene::loop);
    m_timer->start(16);

    // 创建背包：左上角一个小图标，按 Tab 弹出列表
    m_inventoryPanel = new InventoryPanel(viewport());
    m_inventoryPanel->setParent(viewport());
    m_inventoryPanel->show();
    m_inventoryPanel->raise();
    m_inventoryPanel->setGeometry(12, 12, 56, 222);
    connect(m_inventoryPanel, &InventoryPanel::resetProgressRequested,
            this, [this]() {
                GameState::instance()->clearAchievements();
                emit restartRequested();
            });

    // 屏幕下方临时提示条（开门失败等反馈）：统一贴在画面底部
    m_toast = new ToastTip(viewport());
    m_toast->setParent(viewport());
    m_toast->anchorBottom(78);

    // 系统修复密码面板（成员 C）
    m_passwordPanel = new PasswordPanel(viewport());
    m_passwordPanel->setParent(viewport());
    connect(m_passwordPanel, &PasswordPanel::repaired,
            this, &MapScene::onSystemRepaired);
    connect(m_passwordPanel, &PasswordPanel::closed,
            this, [this]() {
                m_passwordOpen = false;
                m_passwordPanel->hide();
            });

    // 结局面板（成员 C，第四阶段）：全屏遮罩，先隐藏
    m_endingPanel = new EndingPanel(viewport());
    m_endingPanel->setParent(viewport());
    m_endingPanel->hide();

    // 转发「重新开始」请求给 GameManager，由它统一重置并回到起点
    connect(
        m_endingPanel,
        &EndingPanel::restartRequested,
        this,
        &MapScene::restartRequested
        );

    // 开局引导（成员 C）：盖在教室页上的三页卡片，只在首次开局弹出
    m_guide = new GuideOverlay(viewport());
    m_guide->setParent(viewport());
    connect(m_guide, &GuideOverlay::finished, this, [this]() {
        m_pressedKeys.clear();
        if (m_player)
            m_player->setMovement(0, 0);
        setFocus();
    });

    m_lastIdlePos = QPointF(0, 0);

    // 进度一变，顶部目标就跟着换：拾取道具、拿到线索、修复系统都会触发
    connect(GameState::instance(), &GameState::itemChanged,
            this, &MapScene::refreshObjective);
    connect(GameState::instance(), &GameState::clueChanged,
            this, [this](int) { refreshObjective(); });

    refreshObjective();
}

// 顶部常驻目标：只读 GameState，换文案时点亮一下再渐隐
void MapScene::refreshObjective()
{
    const QString text = HintAdvisor::objective(m_config.id);

    if (text == m_objectiveText)
        return;

    // 首次构造时直接落定，不闪；之后的变化才高亮，提示玩家目标更新了
    m_objectiveGlow = m_objectiveText.isEmpty() ? 0.0 : 1.0;
    m_objectiveText = text;
    viewport()->update();
}

QString MapScene::sceneId() const
{
    return m_config.id;
}

QString MapScene::displayName() const
{
    return m_config.displayName;
}

QString MapScene::npcIdFromChar(QChar ch)
{
    if (ch == 'n')
        return GameState::NAIWA;
    if (ch == 'u')
        return GameState::DOUBAO;
    if (ch == 'p')
        return GameState::PIG;

    return QString();
}

void MapScene::buildWorld()
{
    m_background.load(QStringLiteral(":/assets/backgrounds/game_%1.png").arg(m_config.id));
    const int ts = MapData::tileSize();
    const int rows = m_config.tiles.size();
    const int cols = m_config.tiles.first().size();

    m_scene->setSceneRect(0, 0, cols * ts, rows * ts);

    for (int row = 0; row < rows; ++row) {
        const QString line = m_config.tiles[row];

        for (int col = 0; col < cols; ++col) {
            const QChar ch = line[col];

            if (ch == '#' || ch == 'T' || ch == 'C') {
                auto *obj = new GameObject(
                    col, row, ts, GameObject::typeFromChar(ch)
                    );
                m_scene->addItem(obj);
                // The illustrated perimeter supplies the wall artwork;
                // invisible wall items still block movement.
                if (ch == '#' && !m_background.isNull())
                    obj->setOpacity(0.0);
            }
            else if (m_config.portalTargets.contains(ch)) {
                auto *portal = new Portal(
                    col, row, ts, cols, rows, ch, m_config.portalTargets[ch]
                    );

                m_portals.append(portal);
                m_scene->addItem(portal);
                m_spawns[ch] = QPoint(col, row);
            }
            else if (ch == 'P') {
                m_spawns['P'] = QPoint(col, row);
            }
            else if (ch == 'k') {
                auto *item = new PickupItem(
                    QStringLiteral("key_classroom"), col, row, ts
                    );
                m_items.append(item);
                m_scene->addItem(item);
                m_spawnItems.append({QStringLiteral("key_classroom"), col, row});
            }
            else if (ch == 'o') {
                // 密码纸条（成员 C，第二阶段）
                auto *item = new PickupItem(
                    QStringLiteral("lab_password_note"), col, row, ts
                    );
                m_items.append(item);
                m_scene->addItem(item);
                m_spawnItems.append({QStringLiteral("lab_password_note"), col, row});
            }
            else if (ch == 'c') {
                // 饼干（成员 C，第二阶段）：喂给猪换线索
                auto *item = new PickupItem(
                    QStringLiteral("cookie"), col, row, ts
                    );
                m_items.append(item);
                m_scene->addItem(item);
                m_spawnItems.append({QStringLiteral("cookie"), col, row});
            }
            else if (ch == 'm') {
                // 系统修复终端（成员 C）：走近按 E 弹出密码框
                m_terminal = new Terminal(col, row, ts);
                m_scene->addItem(m_terminal);
            }
            else if (ch == 'S') {
                // 出口场景终点空地标记（成员 C，第四阶段，方案 A）
                m_spawns['S'] = QPoint(col, row);
            }
            else if (ch.isLower()) {
                const QString npc = npcIdFromChar(ch);

                if (!npc.isEmpty()) {
                    QString sprite;

                    for (const NpcSpawn &sp : m_config.npcSpawns) {
                        if (sp.npcId == npc)
                            sprite = sp.spritePath;
                    }

                    auto *npcItem = new Npc(npc, col, row, ts, sprite);

                    connect(
                        npcItem,
                        &Npc::interactRequested,
                        this,
                        &MapScene::npcInteractRequested
                        );

                    m_npcs.append(npcItem);
                    m_scene->addItem(npcItem);
                }
                else {
                    m_spawns[ch] = QPoint(col, row);
                }
            }
        }
    }

    m_player = new Player(ts);
    m_scene->addItem(m_player);

    placePlayer('P');

    computeEdgeMasks();
}

void MapScene::computeEdgeMasks()
{
    const int ts = MapData::tileSize();
    const int rows = m_config.tiles.size();
    const int cols = m_config.tiles.first().size();

    auto charAt = [this, rows, cols](int row, int col) -> QChar {
        if (row < 0 || row >= rows || col < 0 || col >= cols)
            return QChar();
        return m_config.tiles[row][col];
    };

    const auto items = m_scene->items();

    for (QGraphicsItem *it : items) {
        GameObject *obj = dynamic_cast<GameObject *>(it);

        if (!obj)
            continue;

        const QRectF lr = obj->logicalRect();
        const int col = static_cast<int>(lr.left()) / ts;
        const int row = static_cast<int>(lr.top()) / ts;
        const QChar self = charAt(row, col);

        int mask = 0;

        if (charAt(row - 1, col) == self)
            mask |= 1;
        if (charAt(row, col + 1) == self)
            mask |= 2;
        if (charAt(row + 1, col) == self)
            mask |= 4;
        if (charAt(row, col - 1) == self)
            mask |= 8;

        obj->setEdgeMask(mask);
    }
}

QList<QRectF> MapScene::solidRects() const
{
    QList<QRectF> rects;
    const auto items = m_scene->items();

    for (QGraphicsItem *it : items) {
        GameObject *obj = dynamic_cast<GameObject *>(it);

        if (obj)
            rects.append(obj->logicalRect());
    }

    return rects;
}

void MapScene::placePlayer(QChar spawnChar)
{
    const int ts = MapData::tileSize();

    QPoint cell = m_spawns.value(spawnChar, m_spawns.value('P'));

    const qreal x = cell.x() * ts + (ts - 56) / 2.0;
    const qreal y = cell.y() * ts + (ts - 60);

    m_player->setPos(x, y);
    m_player->setMovement(0, 0);

    m_portalCooldown = 8;
    m_fade = 1.0;

    setFocus();
}

// 传送门切到本场景后调用（成员 C）：标记为当前显示页并清理跨场景残留
void MapScene::onEntered()
{
    m_activePage = true;

    // 清掉切页前残留的按住按键，避免旧按键继续驱动本场景玩家
    m_pressedKeys.clear();

    if (m_player)
        m_player->setMovement(0, 0);

    // 切到本页后把焦点收回本视图，保证方向键能落到这里
    setFocus();

    // 顺路刷新一下目标：可能刚在别的场景捡到东西/推进了进度
    refreshObjective();

    // 每张地图本次运行只介绍一次，教室那部分交给开局引导
    if (m_config.id != SceneId::Classroom
        && !m_introShown.contains(m_config.id)) {

        const QString intro = HintAdvisor::sceneIntro(m_config.id);

        if (!intro.isEmpty()) {
            m_introShown.insert(m_config.id);

            // 等淡入结束再弹，别和切场景的黑屏叠在一起
            QTimer::singleShot(800, this, [this, intro]() {
                if (!m_activePage || !m_toast)
                    return;
                if (m_guide && m_guide->isVisible())
                    return;
                if (m_dialogueActive || m_passwordOpen)
                    return;
                if (m_endingPanel && m_endingPanel->isVisible())
                    return;
                m_toast->showHint(intro, 7000);
            });
        }
    }
}

// 传送门离开本场景时调用（成员 C）：标记为非显示页
void MapScene::onLeft()
{
    m_activePage = false;

    // 旧页不再接收输入，清掉残留按键并停住玩家
    m_pressedKeys.clear();

    if (m_player)
        m_player->setMovement(0, 0);
}

// 弹出开局引导（成员 C）：只在首次开局出现，重开不再打断
void MapScene::showOpeningGuide()
{
    if (!m_guide)
        return;

    // 引导期间停住玩家，避免盖着卡片还能走动
    m_pressedKeys.clear();
    if (m_player)
        m_player->setMovement(0, 0);

    m_guide->showBriefing();
}

// 重新开始：清理本场景内的一次性状态（成员 C）
void MapScene::resetForRestart()
{
    // 收起密码面板、对话遮罩
    if (m_passwordPanel)
        m_passwordPanel->hide();
    m_passwordOpen = false;

    if (m_dialogueWidget)
        m_dialogueWidget->hide();
    m_dialogueActive = false;

    // 隐藏结局面板并复位结局触发标志，避免重开后踩出口直接再弹
    if (m_endingPanel)
        m_endingPanel->hide();
    m_endingShown = false;

    // 移除喂猪后落地的隐藏记录（GameState 已由管理器统一清空）。
    // 只有它仍挂在 m_items（即尚未被玩家拾取）时才释放；已拾取的情况
    // 拾取循环里已把 m_recordItem 置空，这里不会进入。
    if (m_recordItem && m_items.contains(m_recordItem)) {
        m_items.removeAll(m_recordItem);
        m_scene->removeItem(m_recordItem);
        delete m_recordItem;
    }
    m_recordItem = nullptr;

    // 把被捡走的常驻道具（钥匙/纸条/饼干）按出生模板放回原位。
    // 重开时 GameState 背包已清空，这里只看该道具当前是否还在 m_items 里：
    // 不在（已被拾取销毁）就按原坐标重新生成，避免重开后位置空缺。
    const int ts = MapData::tileSize();
    for (const SpawnItem &sp : m_spawnItems) {
        bool alive = false;
        for (PickupItem *it : m_items) {
            if (it->itemId() == sp.itemId) {
                alive = true;
                break;
            }
        }
        if (alive)
            continue;

        auto *item = new PickupItem(sp.itemId, sp.col, sp.row, ts);
        m_items.append(item);
        m_scene->addItem(item);
    }

    // 清掉残留按键与各类短冷却，把玩家放回本场景起点
    m_pressedKeys.clear();
    m_doorHintCooldown = 0;
    m_feedCooldown = 0;

    // 卡关计时一起复位，重开后重新开始观察
    m_idleSeconds = 0.0;
    m_hintShown = 0;

    // 情境提示也允许重开后再次出现
    m_pigHintShown = false;
    m_terminalHintShown = false;

    placePlayer('P');

    // 重开后进度归零，把顶部目标换回第一步
    refreshObjective();
}

// 绑定对话框
void MapScene::attachDialogueWidget(DialogueWidget *widget)
{
    if (!widget)
        return;

    m_dialogueWidget = widget;

    // 将对话框放到地图视口上
    widget->setParent(viewport());

    const int margin = 12;
    const int height = 300;

    widget->setGeometry(
        margin,
        viewport()->height() - height - margin,
        viewport()->width() - margin * 2,
        height
        );

    widget->hide();
}

// 设置对话状态
void MapScene::setDialogueActive(bool active)
{
    m_dialogueActive = active;

    if (active) {
        m_pressedKeys.clear();

        if (m_player)
            m_player->setMovement(0, 0);

        if (m_dialogueWidget) {
            m_dialogueWidget->show();
            m_dialogueWidget->raise();
        }
    }
    else {
        if (m_dialogueWidget)
            m_dialogueWidget->hide();

        m_pressedKeys.clear();

        setFocus();
    }
}

void MapScene::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat()) {
        QGraphicsView::keyPressEvent(event);
        return;
    }

    // 开局引导盖在最上层时不接收任何游戏按键，避免边走边关卡片
    if (m_guide && m_guide->isVisible()) {
        QGraphicsView::keyPressEvent(event);
        return;
    }

    // 成员 C：非显示页不接收任何移动/交互按键，避免焦点残留误触发
    if (!m_activePage) {
        QGraphicsView::keyPressEvent(event);
        return;
    }

    // 密码面板打开时，键盘交给输入框，不处理移动/快捷键
    if (m_passwordOpen) {
        QGraphicsView::keyPressEvent(event);
        return;
    }

    if (event->key() == Qt::Key_E) {
        tryInteract();
        return;
    }

    // F：投喂饼干给猪（成员 C，独立按键，不占用对话 E）
    if (event->key() == Qt::Key_F) {
        tryFeedPig();
        return;
    }

    // R：查看隐藏实验记录（成员 C，第三阶段）
    if (event->key() == Qt::Key_R) {
        tryReadRecord();
        return;
    }

    // Tab：弹出/收起背包列表（不和对话键 E 冲突）
    if (event->key() == Qt::Key_Tab) {
        if (m_inventoryPanel)
            m_inventoryPanel->toggleList();
        return;
    }

    // H：卡住了，主动向系统要一句提示（成员 C，UI 优化）
    if (event->key() == Qt::Key_H) {
        tryHint();
        return;
    }

    m_pressedKeys.insert(event->key());

    QGraphicsView::keyPressEvent(event);
}

void MapScene::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat())
        m_pressedKeys.remove(event->key());

    QGraphicsView::keyReleaseEvent(event);
}

void MapScene::loop()
{
    // 成员 C：所有场景的 loop() 并行运行，未显示的旧页直接跳过，
    // 否则旧页玩家仍站在门上会被重复判定传送，造成两页来回闪。
    if (!m_activePage) {
        if (m_player)
            m_player->setMovement(0, 0);
        return;
    }

    // 开局引导打开时暂停世界，卡片关掉之后才允许走动
    if (m_guide && m_guide->isVisible()) {
        m_pressedKeys.clear();
        if (m_player)
            m_player->setMovement(0, 0);
        return;
    }

    if (m_dialogueActive || m_passwordOpen) {
        m_pressedKeys.clear();

        if (m_player)
            m_player->setMovement(0, 0);

        return;
    }

    const qreal now = g_clock.elapsed() / 1000.0;

    qreal dt = now - m_lastFrameMs;
    m_lastFrameMs = now;

    if (dt <= 0 || dt > 0.1)
        dt = 1.0 / 60.0;

    // 淡入推进（放在对话/密码面板早退之后，避免面板打开时卡在全黑）
    if (m_fade > 0.0) {
        m_fade -= dt * 2.8;

        if (m_fade <= 0.0)
            m_fade = 0.0;

        viewport()->update();
    }

    // 目标文案刚变化时的高亮慢慢退掉
    if (m_objectiveGlow > 0.0) {
        m_objectiveGlow = qMax(0.0, m_objectiveGlow - dt * 0.8);
        viewport()->update();
    }

    int hx = 0;
    int hy = 0;

    if (m_pressedKeys.contains(Qt::Key_Left)
        || m_pressedKeys.contains(Qt::Key_A))
        hx -= 1;

    if (m_pressedKeys.contains(Qt::Key_Right)
        || m_pressedKeys.contains(Qt::Key_D))
        hx += 1;

    if (m_pressedKeys.contains(Qt::Key_Up)
        || m_pressedKeys.contains(Qt::Key_W))
        hy -= 1;

    if (m_pressedKeys.contains(Qt::Key_Down)
        || m_pressedKeys.contains(Qt::Key_S))
        hy += 1;

    qreal vx = static_cast<qreal>(hx);
    qreal vy = static_cast<qreal>(hy);

    if (hx != 0 && hy != 0) {
        const qreal inv = 1.0 / qSqrt(2.0);
        vx *= inv;
        vy *= inv;
    }

    m_player->setMovement(vx, vy);
    m_player->tick(dt, solidRects());

    // —— 卡关检测（成员 C，UI 优化）——
    // 玩家位置长时间几乎不变（站在原地震键盘、撞墙、找不到东西）就主动提示，
    // 位置一变就清零，保证提示不会打扰正常探索。
    {
        const QPointF pos = m_player->pos();

        if (QLineF(pos, m_lastIdlePos).length() > 2.0) {
            m_lastIdlePos = pos;
            m_idleSeconds = 0.0;
            m_hintShown = 0;
        }
        else {
            m_idleSeconds += dt;

            const qreal need = (m_hintShown == 0) ? 22.0 : 26.0;

            if (m_idleSeconds > need) {
                m_idleSeconds = 0.0;
                ++m_hintShown;
                m_toast->showHint(
                    HintAdvisor::stuckMessage(m_config.id),
                    7000
                    );
            }
        }
    }

    if (m_portalCooldown > 0)
        --m_portalCooldown;

    if (m_doorHintCooldown > 0)
        --m_doorHintCooldown;

    if (m_feedCooldown > 0)
        --m_feedCooldown;

    if (m_portalCooldown == 0) {
        const QRectF pr = m_player->collisionRect();

        const int mapCols = m_config.tiles.first().size();
        const int mapRows = m_config.tiles.size();
        for (Portal *portal : m_portals) {
            if (pr.intersects(portal->triggerRect())
                && portal->acceptsMovement(vx, vy, mapCols, mapRows)) {
                // 成员 C：门禁判定，不放行就不传送
                if (!tryDoor(portal))
                    break;

                emit portalRequested(
                    portal->targetScene(),
                    portal->spawnChar()
                    );

                m_portalCooldown = 30;
                break;
            }
        }
    }

    autoPickup();
    updateProximityHints();

    // 第四阶段：出口场景踩到终点 S 才判定结局（方案 A）
    tryExitEnding();
}

bool MapScene::tryDoor(Portal *portal)
{
    // 成员 C 门禁：只有「教室 -> 走廊」的 A 门需要门禁卡，其余门直接放行
    const bool lockedDoor =
        m_config.id == SceneId::Classroom &&
        portal->targetScene() == SceneId::Hallway;

    if (!lockedDoor)
        return true;

    if (GameState::instance()->hasItem(QStringLiteral("key_classroom")))
        return true;

    // 没卡：拦住，弹一次提示，短冷却避免每帧重复弹
    if (m_doorHintCooldown == 0) {
        AudioManager::instance()->playEffect(QStringLiteral("error"));
        m_toast->showMessage(QStringLiteral("门锁着，需要门禁卡"));
        m_doorHintCooldown = 90; // 约 1.5 秒
    }

    return false;
}

// 走近可交互对象时的提示：NPC 浮 E 气泡；猪/终端第一次靠近时补一句怎么做
void MapScene::updateProximityHints()
{
    if (!m_player)
        return;

    const QRectF pr = m_player->collisionRect();
    const qreal ts = MapData::tileSize();

    Npc *nearPig = nullptr;

    for (Npc *npc : m_npcs) {
        const qreal distance = QLineF(
                                   pr.center(),
                                   npc->sceneBoundingRect().center()
                                   ).length();

        npc->setHintVisible(distance < ts * 1.6);

        if (npc->npcId() == GameState::PIG && distance < ts * 1.8)
            nearPig = npc;
    }

    // 手里有饼干、还没喂过，靠近猪时提示一次按 F；离开后复位，下次再来还会提醒
    const bool pigReady =
        nearPig != nullptr
        && !GameState::instance()->hasFlag(QStringLiteral("pig_fed"))
        && GameState::instance()->hasItem(QStringLiteral("cookie"));

    if (pigReady && !m_pigHintShown) {
        m_pigHintShown = true;
        m_toast->showHint(
            QStringLiteral("它盯着你手里的饼干——按 F 交给它"),
            5000
            );
    } else if (!pigReady) {
        m_pigHintShown = false;
    }

    // 终端：走近浮 E，第一次靠近且系统未修复时说明用途
    if (m_terminal) {
        const bool usable = !GameState::instance()->systemRepaired();
        const qreal td = QLineF(
                             pr.center(),
                             m_terminal->logicalRect().center()
                             ).length();
        const bool near = td < ts * 1.6;

        m_terminal->setHintVisible(near && usable);

        if (near && usable && !m_terminalHintShown) {
            m_terminalHintShown = true;
            m_toast->showHint(
                QStringLiteral("这台终端能恢复验收程序——按 E 看看"),
                6000
                );
        } else if (!near || !usable) {
            m_terminalHintShown = false;
        }
    }
}

void MapScene::tryInteract()
{
    if (m_dialogueActive || m_passwordOpen)
        return;

    const QRectF pr = m_player->collisionRect();

    // 先看是否走近系统修复终端（成员 C）
    if (m_terminal) {
        const qreal td = QLineF(
                             pr.center(),
                             m_terminal->logicalRect().center()
                             ).length();

        if (td < MapData::tileSize() * 1.6) {
            tryTerminal();
            return;
        }
    }

    // —— E 只负责和 NPC 对话（道具改为走近自动拾取）——
    Npc *best = nullptr;
    qreal bestDist = 1e9;

    for (Npc *npc : m_npcs) {
        const qreal d = QLineF(
                            pr.center(),
                            npc->sceneBoundingRect().center()
                            ).length();

        if (d < MapData::tileSize() * 1.6 && d < bestDist) {
            best = npc;
            bestDist = d;
        }
    }

    if (best) {
        AudioManager::instance()->playEffect(QStringLiteral("click"));
        if (GameState::instance()->hasFlag(QStringLiteral("talked_") + best->npcId())) {
            m_toast->showMessage(QStringLiteral("你已经与该 NPC 对话过哦"));
            return;
        }
        best->requestInteract();
    }
}

void MapScene::tryTerminal()
{
    // 已修复过就不必再输
    if (GameState::instance()->systemRepaired()) {
        m_toast->showMessage(QStringLiteral("系统已经修复好了"));
        return;
    }

    m_passwordOpen = true;
    m_passwordPanel->openPanel();
}

void MapScene::onSystemRepaired()
{
    AudioManager::instance()->playEffect(QStringLiteral("success"));
    GameState::instance()->setSystemRepaired(true);
    m_passwordPanel->hide();
    m_passwordOpen = false;
    m_toast->showMessage(QStringLiteral("系统修复成功！封锁已解除"));

    // 进度推进，卡关计时清零
    m_idleSeconds = 0.0;
    m_hintShown = 0;

    // 修复完成没有专门的信号，这里手动把顶部目标推进到下一阶段
    refreshObjective();

    // 成员 C：密码输入正确后直接判定并弹出结局面板，错误密码不弹
    if (!m_endingShown) {
        m_endingShown = true;

        const EndingJudge::Result result = EndingJudge::judgeDetailed();

        // 停住玩家操作，避免结局面板弹出后还能走动
        m_pressedKeys.clear();
        if (m_player)
            m_player->setMovement(0, 0);

        m_endingPanel->showEnding(result.type, result.specialNpcs);
    }
}

void MapScene::tryFeedPig()
{
    if (m_dialogueActive || m_passwordOpen)
        return;

    // 找最近的猪
    Npc *pig = nullptr;
    qreal bestDist = 1e9;
    const QRectF pr = m_player->collisionRect();

    for (Npc *npc : m_npcs) {
        if (npc->npcId() != GameState::PIG)
            continue;

        const qreal d = QLineF(
                            pr.center(),
                            npc->sceneBoundingRect().center()
                            ).length();

        if (d < MapData::tileSize() * 1.8 && d < bestDist) {
            pig = npc;
            bestDist = d;
        }
    }

    if (!pig)
        return; // 没靠近猪，不打扰

    // 已喂过：避免重复消耗
    if (GameState::instance()->hasFlag(QStringLiteral("pig_fed"))) {
        if (m_feedCooldown == 0) {
            m_toast->showMessage(QStringLiteral("猪已经吃饱了"));
            m_feedCooldown = 90;
        }
        return;
    }

    // 没有饼干
    if (!GameState::instance()->hasItem(QStringLiteral("cookie"))) {
        if (m_feedCooldown == 0) {
            m_toast->showMessage(QStringLiteral("身上没有饼干，没法喂"));
            m_feedCooldown = 90;
        }
        return;
    }

    // 投喂成功：消耗饼干，打标记，记一条线索（具体线索内容后续与成员 B 对齐）
    GameState::instance()->removeItem(QStringLiteral("cookie"));
    AudioManager::instance()->playEffect(QStringLiteral("pickup"));
    GameState::instance()->setFlag(QStringLiteral("pig_fed"));
    GameState::instance()->addClue(QStringLiteral("pig_clue"));

    // 第三阶段：猪想起了什么，在它旁边掉落一份隐藏实验记录，走近可拾取
    if (!m_recordItem) {
        const int ts = MapData::tileSize();
        const QPointF pc = pig->sceneBoundingRect().center();
        const int col = qBound(1, static_cast<int>(pc.x() / ts) + 1,
                              m_config.tiles.first().size() - 2);
        const int row = qBound(1, static_cast<int>(pc.y() / ts),
                               m_config.tiles.size() - 2);

        m_recordItem = new PickupItem(
            QStringLiteral("hidden_record"), col, row, ts
            );
        m_items.append(m_recordItem);
        m_scene->addItem(m_recordItem);
    }

    m_toast->showMessage(QStringLiteral("你把饼干喂给了猪，它似乎想起了什么，掉出一份记录"));
    m_feedCooldown = 90;
}

// 按 R：查看背包里的密码纸条 / 隐藏实验记录（成员 C）
// 身上有密码纸条时先看纸条上的循环代码（线索：循环终止条件即密码）；
// 没有纸条才看喂猪得到的隐藏记录。
void MapScene::tryReadRecord()
{
    if (m_dialogueActive || m_passwordOpen)
        return;

    // 优先查看密码纸条：上面只印着一段验收程序的 for 循环代码，
    // 纸条本身不提示答案；玩家在与豆包对话后，由豆包提醒“检查循环终止条件”，
    // 再自己回头看纸条、从循环条件推出管理员密码。
    if (GameState::instance()->hasItem(QStringLiteral("lab_password_note"))) {
        m_toast->showMessage(
            QStringLiteral(
                "密码纸条（管理员修复备忘）：\n"
                "// 自动验收程序源码片段\n"
                "for (int i = 0; i < 2024; i++) {\n"
                "    runAutoCheck();\n"
                "}"
                ),
            12000
            );
        return;
    }

    if (!GameState::instance()->hasItem(QStringLiteral("hidden_record"))) {
        m_toast->showMessage(QStringLiteral("背包里没有可查看的记录"));
        return;
    }

    m_toast->showMessage(
        QStringLiteral("隐藏实验记录：\n实验楼的封锁并非故障，而是一套存在 Bug 的自动实训验收程序。\n它误判项目未完成，才把整栋楼锁了起来。"),
        9000
        );
}

// 按 H / 卡关时：给一句具体的下一步提示（成员 C，UI 优化）
void MapScene::tryHint()
{
    if (m_dialogueActive || m_passwordOpen)
        return;

    if (!m_toast)
        return;

    m_toast->showHint(
        HintAdvisor::stuckMessage(m_config.id),
        8000
        );

    // 手动要过一次提示，把自动提示的计时往后推，避免紧接着又弹
    m_idleSeconds = 0.0;
    m_hintShown = qMax(1, m_hintShown);
}

// 出口场景踩终点 S：判定结局并弹出结局面板（成员 C，第四阶段，方案 A）
void MapScene::tryExitEnding()
{
    if (m_endingShown)
        return;

    // 只在出口场景触发
    if (m_config.id != SceneId::Exit)
        return;

    // S 是地图里的终点空地标记，buildWorld 已把它收进 m_spawns
    if (!m_spawns.contains('S'))
        return;

    const int ts = MapData::tileSize();
    const QPoint cell = m_spawns.value('S');
    const QRectF targetRect(
        cell.x() * ts, cell.y() * ts, ts, ts
        );

    const QRectF pr = m_player->collisionRect();

    if (!pr.intersects(targetRect))
        return;

    m_endingShown = true;

    const EndingJudge::Result result = EndingJudge::judgeDetailed();

    AudioManager::instance()->playEffect(QStringLiteral("ending"));

    // 弹结局面板并停住玩家操作
    m_pressedKeys.clear();
    if (m_player)
        m_player->setMovement(0, 0);

    m_endingPanel->showEnding(result.type, result.specialNpcs);
}

// 走近道具自动拾取，无需按键
void MapScene::autoPickup(){
    if (!m_player)
        return;

    const QRectF pr = m_player->collisionRect();

    for (int i = m_items.size() - 1; i >= 0; --i) {
        PickupItem *item = m_items[i];

        const qreal d = QLineF(
                            pr.center(),
                            item->logicalRect().center()
                            ).length();

        if (d < MapData::tileSize() * 1.6) {
            GameState::instance()->addItem(item->itemId());
            AudioManager::instance()->playEffect(QStringLiteral("pickup"));

            // 捡到东西时给一条即时反馈 + 一句怎么用，玩家不用去翻背包才知道
            if (m_toast) {
                const QString name =
                    InventoryPanel::itemName(item->itemId());
                const QString usage =
                    InventoryPanel::pickupTip(item->itemId());

                m_toast->showMessage(
                    usage.isEmpty()
                        ? QStringLiteral("捡到：%1").arg(name)
                        : QStringLiteral("捡到：%1 · %2").arg(name, usage),
                    usage.isEmpty() ? 2400 : 3600
                    );
            }

            // 有进展了，卡关计时清零
            m_idleSeconds = 0.0;
            m_hintShown = 0;

            qDebug() << "自动捡到:" << item->itemId()
                     << "背包:" << GameState::instance()->inventory();
            m_items.removeAt(i);
            m_scene->removeItem(item);
            // 若被拾取的正是喂猪掉落的隐藏记录，清空专属指针，
            // 否则重开 resetForRestart() 会拿到悬空指针并 double free。
            if (item == m_recordItem)
                m_recordItem = nullptr;
            delete item;
        }
    }
}

void MapScene::drawBackground(QPainter *painter, const QRectF &rect)
{
    const int ts = MapData::tileSize();
    const QRectF sr = m_scene->sceneRect();

    painter->fillRect(rect, QColor(24, 28, 40));

    if (!m_background.isNull()) {
        painter->save();
        painter->setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter->drawPixmap(sr, m_background, QRectF(m_background.rect()));
        painter->restore();
        return;
    }

    const int c0 = qMax(
        0,
        static_cast<int>(qFloor(rect.left() / ts))
        );

    const int c1 = qMin(
        m_config.tiles.first().size(),
        static_cast<int>(qCeil(rect.right() / ts))
        );

    const int r0 = qMax(
        0,
        static_cast<int>(qFloor(rect.top() / ts))
        );

    const int r1 = qMin(
        m_config.tiles.size(),
        static_cast<int>(qCeil(rect.bottom() / ts))
        );

    for (int row = r0; row < r1; ++row) {
        for (int col = c0; col < c1; ++col) {
            const QRectF cell(col * ts, row * ts, ts, ts);

            const bool even = (row + col) % 2 == 0;
            const QPixmap pm = TileArt::floor(even);

            if (pm.isNull()) {
                painter->fillRect(
                    cell,
                    even ? QColor(48, 56, 78) : QColor(44, 51, 72)
                    );
            }
            else {
                painter->drawPixmap(cell, pm, QRectF(pm.rect()));
            }
        }
    }

    // 径向暗角：视线聚焦到画面中心，同时让视野边缘显得更深沉
    QRadialGradient vignette(
        rect.center(),
        qMax(rect.width(), rect.height()) * 0.72
        );
    vignette.setColorAt(0.0, QColor(6, 9, 16, 0));
    vignette.setColorAt(0.72, QColor(6, 9, 16, 40));
    vignette.setColorAt(1.0, QColor(4, 6, 12, 130));
    painter->fillRect(rect, vignette);

    Q_UNUSED(sr)
}

void MapScene::drawForeground(QPainter *painter, const QRectF &rect)
{
    QGraphicsView::drawForeground(painter, rect);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::TextAntialiasing, true);

    // 左上角场景名标签：切场景后能立刻确认自己到了哪一层
    const QRectF sr = m_scene->sceneRect();
    const QRectF vr = rect;

    // 顶部场景名胶囊
    QRectF namePill;

    if (vr.intersects(QRectF(sr.left(), sr.top(), sr.width(), 52))) {
        const QString name = m_config.displayName.isEmpty()
                                 ? QStringLiteral("实验楼")
                                 : m_config.displayName;

        QFont f = painter->font();
        f.setPixelSize(17);
        f.setBold(true);
        painter->setFont(f);

        const QFontMetricsF fm(f);
        const qreal padH = 13.0;
        const qreal dot = 8.0;
        const qreal textW = fm.horizontalAdvance(name);
        const qreal w = padH * 2 + dot + 8.0 + textW;
        const qreal h = fm.height() + 12.0;

        // 顶部居中：左上角被背包按钮占了，放中间不会被遮
        namePill = QRectF(sr.center().x() - w / 2.0, sr.top() + 12, w, h);

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(12, 18, 30, 190));
        painter->drawRoundedRect(namePill, h / 2.0, h / 2.0);

        painter->setBrush(QColor(96, 210, 190));
        painter->drawEllipse(
            QPointF(namePill.left() + padH + dot / 2.0, namePill.center().y()),
            dot / 2.0,
            dot / 2.0
            );

        painter->setPen(QColor(226, 238, 246));
        painter->drawText(
            QRectF(
                namePill.left() + padH + dot + 8.0,
                namePill.top(),
                textW + 2.0,
                h
                ),
            Qt::AlignLeft | Qt::AlignVCenter,
            name
            );
    }

    // 常驻「当前目标」：放在画面左下角；刚更新时金色亮一下再褪回灰蓝
    if (!m_objectiveText.isEmpty()) {
        QFont f = painter->font();
        f.setPixelSize(13);
        f.setBold(false);
        painter->setFont(f);

        const QFontMetricsF fm(f);
        const QString text = QStringLiteral("目标 · %1").arg(m_objectiveText);
        const qreal maxW = qMax<qreal>(260.0, sr.width() - 230.0);
        const QString shown =
            fm.elidedText(text, Qt::ElideRight, maxW);
        const qreal padH = 12.0;
        const qreal w = fm.horizontalAdvance(shown) + padH * 2.0;
        const qreal h = fm.height() + 10.0;

        const QRectF pill(
            sr.left() + 14.0,
            sr.bottom() - h - 12.0,
            w,
            h
            );

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(12, 18, 30, 165));
        painter->drawRoundedRect(pill, h / 2.0, h / 2.0);

        painter->setPen(m_objectiveGlow > 0.0
                            ? QColor(245, 213, 138)
                            : QColor(169, 187, 204, 225));
        painter->drawText(pill.adjusted(padH, 0.0, -padH, 0.0),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          shown);
    }

    // 右下角常驻一个很轻的求助角标，让新玩家随时知道按 H 能问路
    if (!m_dialogueActive
        && !m_passwordOpen
        && !(m_guide && m_guide->isVisible())
        && !(m_endingPanel && m_endingPanel->isVisible())
        && vr.intersects(QRectF(sr.left(), sr.bottom() - 48.0,
                                sr.width(), 48.0))) {

        QFont f = painter->font();
        f.setPixelSize(11);
        f.setBold(false);
        painter->setFont(f);

        const QFontMetricsF fm(f);
        const QString text = QStringLiteral("H  卡关求助");
        const qreal w = fm.horizontalAdvance(text) + 22.0;
        const qreal h = fm.height() + 9.0;
        const QRectF chip(
            sr.right() - w - 14.0,
            sr.bottom() - h - 12.0,
            w,
            h
            );

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(12, 18, 30, 150));
        painter->drawRoundedRect(chip, h / 2.0, h / 2.0);
        painter->setPen(QColor(145, 169, 200, 200));
        painter->drawText(chip, Qt::AlignCenter, text);
    }

    // 切场景淡入：从全黑渐显，避免画面硬切
    if (m_fade > 0.001) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0, 0, 0, static_cast<int>(255 * qBound(0.0, m_fade, 1.0))));
        painter->drawRect(vr);
    }

    painter->restore();
}

// 窗口大小改变时，重新调整对话框位置
void MapScene::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);

    if (m_dialogueWidget) {
        const int margin = 12;
        const int height = 300;

        m_dialogueWidget->setGeometry(
            margin,
            viewport()->height() - height - margin,
            viewport()->width() - margin * 2,
            height
            );
    }

    if (m_inventoryPanel) {
        m_inventoryPanel->setGeometry(12, 12, 56, 222);
    }

    // ToastTip 自己贴底居中，这里不再手动摆位置

    if (m_passwordPanel) {
        const int x = (viewport()->width() - m_passwordPanel->width()) / 2;
        const int y = (viewport()->height() - m_passwordPanel->height()) / 2;
        m_passwordPanel->move(qMax(0, x), qMax(0, y));
    }

    // 开局引导要始终铺满整个视口
    if (m_guide && m_guide->isVisible()) {
        m_guide->setGeometry(0, 0, viewport()->width(), viewport()->height());
    }
}
