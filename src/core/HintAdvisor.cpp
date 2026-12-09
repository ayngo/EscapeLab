#include "core/HintAdvisor.h"

#include "core/EndingJudge.h"
#include "core/GameState.h"
#include "core/MapData.h"

#include <QRandomGenerator>

namespace HintAdvisor {

QString objective(const QString &sceneId)
{
    Q_UNUSED(sceneId)

    GameState *state = GameState::instance();

    if (!state->hasItem(QStringLiteral("key_classroom")))
        return QStringLiteral("找到教室里的门禁卡，从右侧门离开");

    if (!state->hasFlag(QStringLiteral("pig_fed"))) {
        if (!state->hasItem(QStringLiteral("cookie")))
            return QStringLiteral("去走廊捡起饼干，喂给那头饿猪");
        return QStringLiteral("把饼干喂给走廊的猪（靠近按 F）");
    }

    if (!state->hasItem(QStringLiteral("lab_password_note"))
        && !state->systemRepaired()) {
        return QStringLiteral("进计算机实验室找密码纸条（按 R 查看）");
    }

    if (!state->systemRepaired())
        return QStringLiteral("用出口房间右上方的终端修复系统（按 E）");

    if (!state->hasAllClues()) {
        return QStringLiteral("离更完整的结局还差线索（%1 / %2）")
            .arg(state->clueCount())
            .arg(state->totalClues());
    }

    return QStringLiteral("走到出口房间中央的空地，结束今晚");
}

QString sceneIntro(const QString &sceneId)
{
    if (sceneId == SceneId::Hallway) {
        return QStringLiteral(
            "走廊——地上的东西走近就会自动捡起；"
            "那头猪饿得直哼哼，手里有饼干就按 F 喂它。");
    }

    if (sceneId == SceneId::Lab) {
        return QStringLiteral(
            "计算机实验室——密码纸条会自动捡起，按 R 能读上面的代码，"
            "管理员密码就藏在循环里。");
    }

    if (sceneId == SceneId::Exit) {
        return QStringLiteral(
            "实验楼出口——右上方那台终端是修复系统的关键，走近按 E；"
            "修好后走到房间中央的空地，这一晚就结束了。");
    }

    return QString();
}

QString nextStep(const QString &sceneId)
{
    GameState *state = GameState::instance();

    // 1. 还没拿到门禁卡：教室里的 k 就是它
    if (!state->hasItem(QStringLiteral("key_classroom"))) {
        return QStringLiteral(
            "教室里地上有一张金色的门禁卡，走近会自动捡起来；"
            "拿到后走到右侧的绿色门洞，就能离开教室。");
    }

    // 2. 想去喂猪但身上没饼干：饼干在走廊
    if (!state->hasFlag(QStringLiteral("pig_fed"))
        && !state->hasItem(QStringLiteral("cookie"))) {
        return QStringLiteral(
            "走廊的猪好像想吃东西——走廊地板上有一块饼干，"
            "捡到后靠近猪按 F 投喂，它会把知道的告诉你。");
    }

    // 3. 还没捡密码纸条：在计算机实验室
    if (!state->hasItem(QStringLiteral("lab_password_note"))
        && !state->systemRepaired()) {
        return QStringLiteral(
            "从走廊右侧的门进入计算机实验室，地上有一张密码纸条；"
            "捡到后按 R 可以读上面的代码，密码就藏在循环里。");
    }

    // 4. 系统没修：出口房间的终端
    if (!state->systemRepaired()) {
        return QStringLiteral(
            "出口房间右上方那台终端，走近按 E 输入管理员密码就能修复系统。"
            "密码看纸条上的 for 循环：循环条件写的是 i < 多少，答案就是多少。");
    }

    // 5. 系统修好后：还差线索就提醒去聊
    if (!state->hasAllClues()
        && state->clueCount() < state->totalClues()) {
        return QStringLiteral(
            "封锁已经解除。如果还想看更完整的结局，"
            "多和奶蛙、豆包聊几句，并且别忘了用饼干喂猪（线索 %1 / %2）。")
            .arg(state->clueCount())
            .arg(state->totalClues());
    }

    // 6. 已经没什么可做了：直接去终点
    if (sceneId != SceneId::Exit) {
        return QStringLiteral(
            "回到走廊，从最下方那扇门进入实验楼出口，"
            "走到房间中间的空地就会触发结局。");
    }

    return QStringLiteral(
        "走到出口房间中间的空地（地上有标记的位置），就能触发出结局。");
}

QString stuckMessage(const QString &sceneId)
{
    // 换几种说法轮流出现，别让求助提示每次都一模一样
    static const QStringList prefixes = {
        QStringLiteral("卡住了？试试这样——"),
        QStringLiteral("给你一个方向——"),
        QStringLiteral("别急，下一步在这里——"),
        QStringLiteral("换个思路看看——")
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
            "系统还没有修复：出口房间的终端，走近按 E 输入管理员密码。"));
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
            gaps.append(QStringLiteral("与%1的好感 %2 / %3，可以多聊几轮。")
                            .arg(n.name)
                            .arg(value)
                            .arg(EndingJudge::TRUE_AFFINITY));
        }
    }

    if (!state->hasAllClues()) {
        gaps.append(QStringLiteral("隐藏线索 %1 / %2，喂猪和认真对话都能拿到。")
                        .arg(state->clueCount())
                        .arg(state->totalClues()));
    }

    return gaps;
}

} // namespace HintAdvisor