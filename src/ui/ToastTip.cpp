#include "ui/ToastTip.h"

#include <QLabel>
#include <QTimer>
#include <QHBoxLayout>
#include <QtGlobal>

ToastTip::ToastTip(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("ToastTip");
    setAttribute(Qt::WA_StyledBackground, true);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(18, 10, 18, 10);
    layout->setSpacing(10);

    // 「提示」小标签：只在 showHint 时出现，用来区分反馈与引导
    m_tag = new QLabel(QStringLiteral("提示"), this);
    m_tag->setObjectName("toastTag");
    m_tag->setStyleSheet(
        "QLabel#toastTag {"
        "  color: #60D2BE; font-size: 12px; font-weight: bold;"
        "  border: 1px solid rgba(96, 210, 190, 150);"
        "  border-radius: 6px; padding: 1px 6px;"
        "}"
        );
    m_tag->hide();

    m_label = new QLabel("", this);
    m_label->setObjectName("toastText");
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setWordWrap(true);

    layout->addWidget(m_tag, 0, Qt::AlignVCenter);
    layout->addWidget(m_label, 1);

    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &ToastTip::hide);

    showMessageStyle();
    hide();
}

void ToastTip::showMessageStyle()
{
    setStyleSheet(
        "#ToastTip {"
        "  background-color: rgba(15, 24, 42, 235);"
        "  border: 2px solid #F5D58A;"
        "  border-radius: 10px;"
        "}"
        "QLabel#toastText { color: #F5D58A; font-size: 15px; font-weight: bold; }"
        );
}

void ToastTip::showHintStyle()
{
    setStyleSheet(
        "#ToastTip {"
        "  background-color: rgba(13, 30, 38, 238);"
        "  border: 2px solid #60D2BE;"
        "  border-radius: 10px;"
        "}"
        "QLabel#toastText { color: #DFF7F2; font-size: 14px; }"
        );
}

void ToastTip::showMessage(const QString &text, int durationMs)
{
    showTone(text, durationMs, false);
}

void ToastTip::showHint(const QString &text, int durationMs)
{
    showTone(text, durationMs, true);
}

void ToastTip::anchorBottom(int margin)
{
    m_bottomMargin = margin;
    reposition();
}

void ToastTip::showTone(const QString &text, int durationMs, bool hint)
{
    if (hint)
        showHintStyle();
    else
        showMessageStyle();

    m_tag->setVisible(hint);
    m_label->setText(text);

    // 先按不限宽量一次自然宽度：短提示按内容自适应；
    // 长文本超过 maxW 才限宽自动换行，避免单行飘条顶出界面。
    // 引导类提示通常更长，给更宽的版心，减少碎行。
    const int maxW = hint ? 640 : 520;
    m_label->setMaximumWidth(QWIDGETSIZE_MAX);
    m_label->adjustSize();
    const int naturalW = m_label->sizeHint().width();

    const int tagW = hint ? m_tag->sizeHint().width() + 10 : 0;

    int w, h;
    if (naturalW + tagW > maxW) {
        m_label->setMaximumWidth(maxW - tagW);
        m_label->adjustSize();
        w = maxW + 40;
        h = m_label->sizeHint().height() + 20;
    } else {
        w = naturalW + tagW + 40;
        h = m_label->sizeHint().height() + 20;
    }
    setFixedSize(qMax(w, 120), h);

    // 文案长短会改变宽度：重新定位（默认水平居中，贴底模式再算一次底边距）
    reposition();

    show();
    raise();

    m_timer->start(durationMs);
}

void ToastTip::reposition()
{
    QWidget *par = parentWidget();

    if (!par)
        return;

    const int nx = (par->width() - width()) / 2;
    const int ny = m_bottomMargin >= 0
                       ? par->height() - height() - m_bottomMargin
                       : y();

    move(qMax(0, nx), qMax(0, ny));
}
