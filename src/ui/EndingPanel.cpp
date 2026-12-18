#include "ui/EndingPanel.h"
#include "core/GameState.h"

#include "core/HintAdvisor.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QResizeEvent>

EndingPanel::EndingPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("EndingPanel");
    setAttribute(Qt::WA_StyledBackground, true);

    // 成员 C：遮罩铺满父容器，卡片用独立布局在正中，避免默认落在左上角
    setStyleSheet(
        "#EndingPanel {"
        "  background-color: rgba(8, 12, 22, 235);"
        "}"
        "#endingCard {"
        "  background-color: rgba(18, 28, 46, 245);"
        "  border: 2px solid #F5D58A;"
        "  border-radius: 14px;"
        "}"
        "QLabel#endingTitle {"
        "  color: #F5D58A; font-size: 30px; font-weight: bold;"
        "}"
        "QLabel#endingDesc {"
        "  color: #D8DCE8; font-size: 16px;"
        "}"
        "QLabel#endingExtra {"
        "  color: #91A9C8; font-size: 13px;"
        "}"
        "QPushButton {"
        "  background-color: #F5D58A; color: #2a2010; border: none;"
        "  border-radius: 8px; padding: 10px 28px; font-weight: bold;"
        "  font-size: 15px;"
        "}"
        );

    // 根布局只负责把卡片推到画面正中央
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setAlignment(Qt::AlignCenter);

    m_card = new QWidget(this);
    m_card->setObjectName("endingCard");
    m_card->setFixedWidth(560);
    root->addWidget(m_card);

    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(36, 30, 36, 30);
    cardLayout->setSpacing(20);
    cardLayout->setAlignment(Qt::AlignCenter);

    m_title = new QLabel(QStringLiteral(""), m_card);
    m_title->setObjectName("endingTitle");
    m_title->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(m_title);

    m_desc = new QLabel(QStringLiteral(""), m_card);
    m_desc->setObjectName("endingDesc");
    m_desc->setAlignment(Qt::AlignCenter);
    m_desc->setWordWrap(true);
    cardLayout->addWidget(m_desc);

    // 成员 C：结局缺口提示，默认隐藏，命中 GOOD / BAD 时才显示
    m_extra = new QLabel(QStringLiteral(""), m_card);
    m_extra->setObjectName("endingExtra");
    m_extra->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_extra->setWordWrap(true);
    m_extra->hide();
    cardLayout->addWidget(m_extra);

    m_restart = new QPushButton(QStringLiteral("重新开始"), m_card);
    m_restart->setCursor(Qt::PointingHandCursor);
    m_restart->setToolTip(
        QStringLiteral("从头再玩一次：换一些回答，看看另外几种结局")
        );
    cardLayout->addWidget(m_restart, 0, Qt::AlignCenter);

    connect(m_restart, &QPushButton::clicked,
            this, &EndingPanel::restartRequested);
}

void EndingPanel::showEnding(EndingJudge::EndingType type,
                             const QStringList &specialNpcs)
{
    GameState::instance()->unlockAchievement(EndingJudge::achievementId(type));
    m_title->setText(EndingJudge::title(type, specialNpcs));
    m_desc->setText(EndingJudge::description(type, specialNpcs));

    // 成员 C：结局复盘提示。TRUE 给"再玩一次"的方向，
    // 其它结局列出"还差什么"，玩家知道下次怎么玩。
    const QStringList gaps = HintAdvisor::missingConditions();

    if (type == EndingJudge::TRUE) {
        m_extra->setText(QStringLiteral(
            "这是最好的结局。\n"
            "想看看别的走向？重新开始，试着偏向某一位伙伴，"
            "会解锁只属于他们的 SPECIAL 结局。"));
        m_extra->show();
    } else if (!gaps.isEmpty()) {
        QString text = QStringLiteral("本作共 4 种结局。\n下一次可以这样补全：");

        for (const QString &gap : gaps)
            text += QStringLiteral("\n· ") + gap;

        m_extra->setText(text);
        m_extra->show();
    } else {
        m_extra->clear();
        m_extra->hide();
    }

    // 铺满父容器（viewport）并把卡片居中，再弹出。
    // 注意：不能用自身 rect()，面板首次显示前未被布局管理，rect() 可能是 0×0。
    if (parentWidget())
        setGeometry(0, 0, parentWidget()->width(), parentWidget()->height());
    show();
    raise();
}

void EndingPanel::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // 父容器尺寸变化（窗口缩放 / 切页）时保持遮罩铺满、卡片居中。
    // 用父容器尺寸兜底，避免自身 rect 为 0 时遮罩消失。
    if (parentWidget())
        setGeometry(0, 0, parentWidget()->width(), parentWidget()->height());
}
