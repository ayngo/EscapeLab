#include "core/EndingJudge.h"

#include "core/GameState.h"

EndingJudge::EndingType EndingJudge::judge()
{
    return judgeDetailed().type;
}

EndingJudge::Result EndingJudge::judgeDetailed()
{
    GameState *state = GameState::instance();

    Result result;

    // 优先级 1：系统没修好 -> BAD（提交失败，最优先）
    if (!state->systemRepaired()) {
        result.type = BAD;
        return result;
    }

    // 先检查真结局：集齐六条线索时三人均可能已达 80，不能被特殊结局抢先截走。
    const int doubao = state->affinity(GameState::DOUBAO);
    const int naiwa = state->affinity(GameState::NAIWA);
    const int pig = state->affinity(GameState::PIG);

    if (doubao >= SPECIAL_AFFINITY)
        result.specialNpcs.append(GameState::DOUBAO);
    if (naiwa >= SPECIAL_AFFINITY)
        result.specialNpcs.append(GameState::NAIWA);
    if (pig >= SPECIAL_AFFINITY)
        result.specialNpcs.append(GameState::PIG);

    // 三人好感都达标 + 集齐全部隐藏线索 -> TRUE
    const bool allAffinity =
        doubao >= TRUE_AFFINITY
        && naiwa >= TRUE_AFFINITY
        && pig >= TRUE_AFFINITY;

    if (allAffinity && state->hasAllClues()) {
        result.type = TRUE;
        return result;
    }

    if (!result.specialNpcs.isEmpty()) {
        result.type = SPECIAL;
        return result;
    }

    // 其余：修好系统但没集齐全部秘密 -> GOOD
    result.type = GOOD;
    return result;
}

QString EndingJudge::npcDisplayName(const QString &npcId)
{
    if (npcId == GameState::DOUBAO)
        return QStringLiteral("豆包");
    if (npcId == GameState::NAIWA)
        return QStringLiteral("奶蛙");
    if (npcId == GameState::PIG)
        return QStringLiteral("猪");
    return npcId;
}

QString EndingJudge::title(EndingType type, const QStringList &specialNpcs)
{
    switch (type) {
    case TRUE:
        return QStringLiteral("TRUE · 黎明之前");
    case SPECIAL: {
        // 成员 C：显示具体是哪一位（或全部）伙伴达到专属线
        if (specialNpcs.size() >= 3)
            return QStringLiteral("SPECIAL · 特别的搭档（全员）");
        QStringList names;
        for (const QString &id : specialNpcs)
            names.append(npcDisplayName(id));
        return QStringLiteral("SPECIAL · 特别的搭档（%1）")
            .arg(names.join(QStringLiteral("、")));
    }
    case GOOD:
        return QStringLiteral("GOOD · 成功逃离");
    case BAD:
        return QStringLiteral("BAD · 未完成的项目");
    }

    return QStringLiteral("");
}

QString EndingJudge::description(EndingType type, const QStringList &specialNpcs)
{
    switch (type) {
    case TRUE:
        return QStringLiteral("三位伙伴的信任都已建立，你集齐了全部隐藏线索，"
                             "和大家一起修复了那套陷入死循环的自动验收程序。"
                             "天亮之前，实验楼的封锁终于解除。");
    case SPECIAL: {
        if (specialNpcs.size() >= 3)
            return QStringLiteral("你与豆包、奶蛙、猪都建立了最深的羁绊，"
                                 "三人同时向你伸出了专属的手。");
        QStringList names;
        for (const QString &id : specialNpcs)
            names.append(npcDisplayName(id));
        return QStringLiteral("你与%1的好感达到了专属线，解锁了只属于你们的剧情。"
                             "在 TA 的帮助下，你顺利离开了实验楼。")
            .arg(names.join(QStringLiteral("、")));
    }
    case GOOD:
        return QStringLiteral("你修复了系统，顺利离开了实验楼。"
                             "虽然没有发现全部秘密，但你成功完成了这次逃离。");
    case BAD:
        return QStringLiteral("系统没有被修复，自动验收程序判定项目未完成。"
                             "Build Failed，实验楼依旧锁着。");
    }

    return QStringLiteral("");
}

QString EndingJudge::achievementId(EndingType type)
{
    switch (type) {
    case TRUE: return QStringLiteral("true");
    case SPECIAL: return QStringLiteral("special");
    case GOOD: return QStringLiteral("good");
    case BAD: return QStringLiteral("bad");
    }
    return QString();
}
