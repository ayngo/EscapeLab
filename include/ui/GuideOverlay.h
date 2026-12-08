#ifndef GUIDEOVERLAY_H
#define GUIDEOVERLAY_H

#include <QWidget>
#include <QStringList>

class QLabel;
class QPushButton;
class QResizeEvent;

/**
 * @brief 开局引导（成员 C）。
 *
 * 点「开始游戏」后，在教室页上盖一层全屏遮罩，用三页卡片把
 * 剧情目标 → 操作键位 → 前期注意事项讲清楚，玩家可以"下一步"翻页，
 * 也可以直接"跳过"。
 *
 * 只在本进程第一次开局时弹一次（从结局重新开始不再打断），
 * 配色沿用 EndingPanel：深蓝遮罩 + 金色描边卡片。
 */
class GuideOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit GuideOverlay(QWidget *parent = nullptr);

    /** 从第一页开始展示；本次运行已经展示过则直接返回。 */
    void showBriefing();

    /** 本次运行（进程）内是否已经展示过开局引导。 */
    static bool shownThisRun();

signals:
    /** 引导关闭（看完或跳过）时发出，外部据此收回键盘焦点。 */
    void finished();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void showPage(int index);
    void closeGuide();

    QWidget *m_card = nullptr;
    QLabel *m_step = nullptr;
    QLabel *m_title = nullptr;
    QLabel *m_body = nullptr;
    QPushButton *m_prev = nullptr;
    QPushButton *m_next = nullptr;
    QPushButton *m_skip = nullptr;

    int m_page = 0;
    QStringList m_titles;
    QStringList m_bodies;
};

#endif // GUIDEOVERLAY_H