#ifndef HINTADVISOR_H
#define HINTADVISOR_H

#include <QString>
#include <QStringList>

/**
 * @brief 卡关提示 / 结局缺口提示（成员 C）。
 *
 * 纯逻辑类：只读取 GameState 与当前场景 id，推算出"玩家下一步该做什么"，
 * 不改任何状态、不碰成员 A 的地图框架和成员 B 的对话数据。
 *
 * 使用方：
 *  - MapScene 在玩家长时间没动时用 stuckMessage() 弹一条 ToastTip；
 *  - MapScene 里按 H 键时同样用 stuckMessage()；
 *  - EndingPanel 用 missingConditions() 列出"下次可以试试"的缺口。
 */
namespace HintAdvisor
{
    /** 根据当前进度与所在场景，给出一句具体的下一步操作提示。 */
    QString nextStep(const QString &sceneId);

    /** 卡关专用提示语（带前缀，可直接丢给 ToastTip）。 */
    QString stuckMessage(const QString &sceneId);

    /** 结局达成后，列出还没满足的条件；全部满足时返回空列表。 */
    QStringList missingConditions();
}

#endif // HINTADVISOR_H