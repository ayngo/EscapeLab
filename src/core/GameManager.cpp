
#include "core/GameManager.h"

#include "core/GameState.h"
#include "core/AudioManager.h"
#include "core/MapData.h"

#include "scenes/StartScene.h"
#include "scenes/MapScene.h"

#include "ui/MainWindow.h"

#include "dialogue/DialogueManager.h"
#include "dialogue/DialogueWidget.h"

GameManager::GameManager(QObject *parent)
    : QObject(parent),
    m_window(new MainWindow()),
    m_startScene(new StartScene()),
    m_dialogueManager(new DialogueManager(this)),
    m_dialogueWidget(new DialogueWidget())
{
    m_pageIndex["start"] =
        m_window->addPage(m_startScene);

    connect(
        m_startScene,
        &StartScene::startGame,
        this,
        &GameManager::startGame
        );

    // 创建所有地图
    const QList<MapConfig> maps = MapData::allMaps();

    for (const MapConfig &cfg : maps) {

        auto *scene = new MapScene(cfg);

        const int index = m_window->addPage(scene);

        m_scenes[cfg.id] = scene;
        m_pageIndex[cfg.id] = index;

        connect(
            scene,
            &MapScene::portalRequested,
            this,
            &GameManager::onPortalRequested
            );

        connect(
            scene,
            &MapScene::npcInteractRequested,
            this,
            &GameManager::onNpcInteract
            );

        // 转发的「重新开始」请求：重置并回到起点（成员 C）
        connect(
            scene,
            &MapScene::restartRequested,
            this,
            &GameManager::onRestartRequested
            );
    }

    // 对话文本更新
    connect(
        m_dialogueManager,
        &DialogueManager::dialogueUpdated,
        this,
        [this]() {

            if (!m_activeScene)
                return;

            const DialogueNode *node =
                m_dialogueManager->currentNode();

            if (!node)
                return;

            const int affinity =
                GameState::instance()->affinity(
                    m_activeScene == nullptr
                        ? QString()
                        : node->id.startsWith("frog")
                              ? GameState::NAIWA
                              : node->speaker == "豆包"
                                    ? GameState::DOUBAO
                                    : node->speaker == "猪"
                                          ? GameState::PIG
                                          : GameState::NAIWA
                    );

            m_dialogueWidget->setNode(
                *node,
                affinity
                );
        }
        );

    // 点击对话框推进
    connect(
        m_dialogueWidget,
        &DialogueWidget::advanceRequested,
        m_dialogueManager,
        &DialogueManager::advance
        );

    // 点击选项
    connect(
        m_dialogueWidget,
        &DialogueWidget::choiceSelected,
        m_dialogueManager,
        &DialogueManager::choose
        );

    // 对话结束
    connect(
        m_dialogueManager,
        &DialogueManager::dialogueFinished,
        this,
        [this]() {

            if (m_activeScene) {
                GameState::instance()->setFlag(QStringLiteral("talked_") + m_activeNpcId);
                m_activeScene->setDialogueActive(false);
            }

            m_activeScene = nullptr;
            m_activeNpcId.clear();
        }
        );

    GameState::instance()->reset();
}

void GameManager::show()
{
    AudioManager::instance()->playMusic(SceneId::Classroom);
    m_window->show();
}

void GameManager::startGame()
{
    AudioManager::instance()->playEffect(QStringLiteral("click"));
    AudioManager::instance()->playMusic(SceneId::Classroom);
    GameState::instance()->reset();

    // 总共设置 6 条好感度隐藏线索
    GameState::instance()->setTotalClues(6);

    // 先摘掉当前对话场景引用，避免 end() 发出 dialogueFinished 时
    // 回调里再去操作即将被复位的场景
    if (m_activeScene) {
        m_activeScene->setDialogueActive(false);
        m_activeScene = nullptr;
        m_activeNpcId.clear();
    }

    // 清理可能残留的对话激活态（end 会同步发出 dialogueFinished）
    if (m_dialogueManager->isActive())
        m_dialogueManager->end();

    // 逐场景清理一次性状态（结局面板、密码/对话遮罩、掉落记录等）
    for (MapScene *scene : m_scenes)
        scene->resetForRestart();

    // 成员 C：开局/重开后，把其它页标记为非显示页，仅教室页为当前页
    for (auto it = m_scenes.begin(); it != m_scenes.end(); ++it) {
        if (it.key() != SceneId::Classroom)
            it.value()->onLeft();
    }

    MapScene *first =
        m_scenes.value(SceneId::Classroom);

    if (first) {
        first->placePlayer('P');
        m_window->switchToPage(
            m_pageIndex[SceneId::Classroom]
            );
        first->onEntered();

        // 成员 C：首次开局弹出开局引导（内部自带一次性标志，重开不再弹）
        first->showOpeningGuide();
    }
}

void GameManager::onRestartRequested()
{
    // 结局面板点「重新开始」：走与开始游戏一致的完整重置流程
    startGame();
}

void GameManager::onPortalRequested(
    const QString &targetScene,
    QChar spawnChar)
{
    MapScene *target = m_scenes.value(targetScene);

    if (!target)
        return;

    AudioManager::instance()->playEffect(QStringLiteral("door"));
    AudioManager::instance()->playMusic(targetScene);

    // 成员 C：所有场景 loop() 并行，切页前先把其它旧页标记为非显示页，
    // 让旧页 loop() 跳过传送门判定，避免旧页玩家仍压门被重复传送、
    // 造成两页之间来回闪。
    for (auto it = m_scenes.begin(); it != m_scenes.end(); ++it) {
        if (it.key() != targetScene)
            it.value()->onLeft();
    }

    target->placePlayer(spawnChar);

    // 切到目标页后，把目标页标记为当前显示页并收回焦点
    m_window->switchToPage(
        m_pageIndex[targetScene]
        );

    target->onEntered();
}

void GameManager::onNpcInteract(const QString &npcId)
{
    // 确定当前发出交互请求的地图
    MapScene *scene =
        qobject_cast<MapScene *>(sender());

    if (!scene)
        return;

    // 不允许同时开启多个对话
    if (m_dialogueManager->isActive())
        return;

    m_activeScene = scene;
    m_activeNpcId = npcId;

    // 将对话框挂载到当前地图
    scene->attachDialogueWidget(
        m_dialogueWidget
        );

    scene->setDialogueActive(true);

    // 开始对话
    if (!m_dialogueManager->start(npcId)) {
        scene->setDialogueActive(false);
        m_activeScene = nullptr;
        m_activeNpcId.clear();
    }
}
