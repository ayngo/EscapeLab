#include "core/HintAdvisor.h"

#include "core/EndingJudge.h"
#include "core/GameState.h"
#include "core/MapData.h"

#include <QRandomGenerator>

namespace HintAdvisor {

QString objective(const QString &sceneId)
{
    GameState *state = GameState::instance();

    if (!state->hasItem(QStringLiteral("key_classroom")))
        return QStringLiteral("先离开这间教室");

    if (sceneId == SceneId::Classroom)
        return QStringLiteral("从右侧的门去走廊");

    if (!state->hasFlag(QStringLiteral("pig_fed"))) {
        if (!state->hasItem(QStringLiteral("cookie")))
            return QStringLiteral("走廊里有位饿着肚子的伙伴，或许能换到消息");
        return QStringLiteral("把身上的食物分给那位伙伴（靠近按 F）");
    }

    if (!state->hasItem(QStringLiteral("lab_password_note"))
        && !state->systemRepaired()) {
        return sceneId == SceneId::Lab
                   ? QStringLiteral("在实验室里找找系统出错的线索")
                   : QStringLiteral("去计算机实验室找找系统出错的线索");
    }

    if (!state->systemRepaired()) {
        return sceneId == SceneId::Exit
                   ? QStringLiteral("走近终端，恢复验收程序")
                   : QStringLiteral("带上线索，去出口恢复验收程序");
    }

    if (!state->hasAllClues()) {
        return QStringLiteral("封锁已解除，但真相还差几块拼图（%1 / %2）")
            .arg(state->clueCount())
            .arg(state->totalClues());
    }

    return QStringLiteral("去出口房间中央，结束今晚");
}

QString sceneIntro(const QString &sceneId)
{
    if (sceneId == SceneId::Hallway) {
        return QStringLiteral(
            "走廊——灯坏了大半，地上散落着些东西。"
            "先看看四周，再决定往哪走。");
    }

    if (sceneId == SceneId::Lab) {
        return QStringLiteral(
            "计算机实验室——几台机器还亮着，像在等谁回来。"
            "系统出错的答案，也许就留在这里。");
    }

    if (sceneId == SceneId::Exit) {
        return QStringLiteral(
            "实验楼出口——封锁装置还在运转。"
            "找到能操作它的地方，带上你一路找到的线索。");
    }

    return QString();
}

QString nextStep(const QString &sceneId)
{
    GameState *state = GameState::instance();

    // 1. 还没拿到门禁卡：给方向，不直接报物品位置
    if (!state->hasItem(QStringLiteral("key_classroom"))) {
        return QStringLiteral(
            "先在这间教室里转转。门需要门禁，能打开它的东西应该就在附近；"
            "和奶蛙聊聊，也许能少走点弯路。");
    }

    // 2. 想去喂猪但身上没饼干：只提示"楼里有吃的"，让玩家自己找
    if (!state->hasFlag(QStringLiteral("pig_fed"))
        && !state->hasItem(QStringLiteral("cookie"))) {
        return QStringLiteral(
            "走廊里的伙伴一直哼哼，像是饿了。楼里应该留着能填肚子的东西——"
            "找到后靠近它，按 F 交给它。");
    }

    // 3. 还没捡密码纸条：指出房间，不解释谜底
    if (!state->hasItem(QStringLiteral("lab_password_note"))
        && !state->systemRepaired()) {
        return QStringLiteral(
            "去计算机实验室看看。那里也许留着系统出错的线索；"
            "地上的东西走近会自动捡起，拿到后按 R 读一读。");
    }

    // 4. 系统没修：告诉目标与操作，密码让玩家自己推
    if (!state->systemRepaired()) {
        return QStringLiteral(
            "出口房间有一台终端。带上你找到的线索，按 E 试着恢复系统——"
            "密码得从线索里自己推。");
    }

    // 5. 系统修好后：还差线索就提醒去交流
    if (!state->hasAllClues()
        && state->clueCount() < state->totalClues()) {
        return QStringLiteral(
            "封锁解除了，但还有些事没弄明白。"
            "和奶蛙、豆包多聊几轮，也别忽略走廊里那位伙伴（线索 %1 / %2）。")
            .arg(state->clueCount())
            .arg(state->totalClues());
    }

    // 6. 已经没什么可做了：直接去终点
    if (sceneId != SceneId::Exit) {
        return QStringLiteral(
            "回到走廊，从最下方的门去出口；"
            "站到房间中央的空地上，今晚就结束了。");
    }

    return QStringLiteral(
        "走到出口房间中间的空地（地上有标记的位置），就能结束今晚。");
}

QString stuckMessage(const QString &sceneId)
{
    // 换几种说法轮流出现，别让求助提示每次都一模一样
    static const QStringList prefixes = {
        QStringLiteral("别急着乱走，线索通常就在附近——"),
        QStringLiteral("换一个角度想想——"),
        QStringLiteral("这栋楼里还有没被注意到的地方——"),
        QStringLiteral("给你一个方向，剩下的自己找——")
    };

    const int index = QRandomGenerator::global()->bounded(prefixes.size());

    return QStringLiteral("%1\n%2")
        .arg(prefixes.at(index))
        .arg(nextStep(sceneId));
}

QStringList missingConditions()
{
    GameState *state = GameState::instance();
    QStringList gaps;

    if (!state->systemRepaired()) {
        gaps.append(QStringLiteral(
            "验收程序还没有恢复：出口房间的终端在等一串管理员密码。"));
        return gaps;
    }

    struct NpcLine {
        QString id;
        QString name;
    };

    const QList<NpcLine> npcs = {
        {GameState::NAIWA, QStringLiteral("奶蛙")},
        {GameState::DOUBAO, QStringLiteral("豆包")},
        {GameState::PIG, QStringLiteral("猪")}
    };

    for (const NpcLine &n : npcs) {
        const int value = state->affinity(n.id);

        if (value < EndingJudge::TRUE_AFFINITY) {
            gaps.append(QStringLiteral("和%1的关系还差 %2（当前 %3 / %4），"
                                        "多聊几轮，回答会影响关系。")
                            .arg(n.name)
                            .arg(EndingJudge::TRUE_AFFINITY - value)
                            .arg(value)
                            .arg(EndingJudge::TRUE_AFFINITY));
        }
    }

    if (!state->hasAllClues()) {
        gaps.append(QStringLiteral("还有 %1 条隐藏线索没被发现（%2 / %3）。")
                        .arg(state->totalClues() - state->clueCount())
                        .arg(state->clueCount())
                        .arg(state->totalClues()));
    }

    return gaps;
}

} // namespace HintAdvisor
