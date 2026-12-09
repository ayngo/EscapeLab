#ifndef TOASTTIP_H
#define TOASTTIP_H

#include <QWidget>

class QLabel;
class QTimer;

/**
 * @brief 屏幕中央临时提示条（成员 C）。
 *
 * 浮在地图视口上方，用于开门失败、操作反馈等简短中文提示。
 * 调用 showMessage(text) 显示，几秒后自动隐藏；重复调用会重置计时。
 * 不依赖任何队友模块，可独立挂载到任意视口。
 */
class ToastTip : public QWidget
{
    Q_OBJECT

public:
    explicit ToastTip(QWidget *parent = nullptr);

    /** 显示一条提示，durationMs 毫秒后自动隐藏（默认 2500ms）。 */
    void showMessage(const QString &text, int durationMs = 2500);

    /**
     * @brief 显示一条"引导类"提示（青色，带「提示」小标签，默认更久）。
     *
     * 与普通操作反馈区分开：拾取道具用 showMessage（金色），
     * 目标/情境/求助用 showHint，让玩家一眼分清"发生了什么"和"该做什么"。
     */
    void showHint(const QString &text, int durationMs = 6000);

    /**
     * @brief 改为贴父容器底部居中显示，margin 为距底边像素。
     *
     * 地图里的提示统一放在画面下方，避免压住顶部场景名与目标信息。
     */
    void anchorBottom(int margin = 70);

private:
    void showTone(const QString &text, int durationMs, bool hint);
    void showMessageStyle();
    void showHintStyle();
    void reposition();

    QLabel *m_tag;
    QLabel *m_label;
    QTimer *m_timer;

    /** 小于 0 表示沿用外部移动的位置；>=0 表示贴底居中。 */
    int m_bottomMargin = -1;
};

#endif // TOASTTIP_H
