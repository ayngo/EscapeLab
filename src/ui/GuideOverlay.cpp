#include "ui/GuideOverlay.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace {
// 本次运行是否已经弹过开局引导：从结局重新开始时不重复打断
bool g_shownThisRun = false;
}

GuideOverlay::GuideOverlay(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("GuideOverlay");
    setAttribute(Qt::WA_StyledBackground, true);

    // 与 EndingPanel 同一套视觉：深色遮罩 + 深蓝卡片 + 金色描边
    setStyleSheet(
        "#GuideOverlay {"
        "  background-color: rgba(8, 12, 22, 232);"
        "}"
        "#guideCard {"
        "  background-color: rgba(18, 28, 46, 248);"
        "  border: 2px solid #F5D58A;"
        "  border-radius: 14px;"
        "}"
        "QLabel#guideStep {"
        "  color: #91A9C8; font-size: 13px;"
        "}"
        "QLabel#guideTitle {"
        "  color: #F5D58A; font-size: 24px; font-weight: bold;"
        "}"
        "QLabel#guideBody {"
        "  color: #D8DCE8; font-size: 15px;"
        "}"
        "QPushButton {"
        "  background-color: #F5D58A; color: #2a2010; border: none;"
        "  border-radius: 8px; padding: 9px 26px;"
        "  font-size: 15px; font-weight: bold;"
        "}"
        "QPushButton#guidePrev {"
        "  background-color: rgba(255,255,255,35); color: #E8EEFA;"
        "}"
        "QPushButton#guideSkip {"
        "  background: transparent; color: #91A9C8;"
        "  border: none; padding: 6px 10px; font-size: 13px; font-weight: normal;"
        "}"
        "QPushButton#guideSkip:hover { color: #F5D58A; }"
        );

    // 卡片贴住父容器：遮罩铺满，卡片整体靠中间偏上，避免盖住底部操作区
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addStretch(1);

    auto *centerRow = new QHBoxLayout();
    centerRow->addStretch(1);

    m_card = new QWidget(this);
    m_card->setObjectName("guideCard");
    m_card->setFixedWidth(600);
    centerRow->addWidget(m_card);
    centerRow->addStretch(1);

    root->addLayout(centerRow);
    root->addStretch(1);

    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(34, 26, 34, 24);
    cardLayout->setSpacing(14);

    // 顶部：页码 + 跳过
    auto *topRow = new QHBoxLayout();
    m_step = new QLabel(QStringLiteral("1 / 3"), m_card);
    m_step->setObjectName("guideStep");
    m_skip = new QPushButton(QStringLiteral("跳过引导"), m_card);
    m_skip->setObjectName("guideSkip");
    m_skip->setCursor(Qt::PointingHandCursor);
    topRow->addWidget(m_step);
    topRow->addStretch();
    topRow->addWidget(m_skip);
    cardLayout->addLayout(topRow);

    m_title = new QLabel(QStringLiteral(""), m_card);
    m_title->setObjectName("guideTitle");
    m_title->setWordWrap(true);
    cardLayout->addWidget(m_title);

    m_body = new QLabel(QStringLiteral(""), m_card);
    m_body->setObjectName("guideBody");
    m_body->setWordWrap(true);
    m_body->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_body->setMinimumHeight(190);
    cardLayout->addWidget(m_body);

    // 底部按钮行
    auto *btnRow = new QHBoxLayout();
    m_prev = new QPushButton(QStringLiteral("上一步"), m_card);
    m_prev->setObjectName("guidePrev");
    m_prev->setCursor(Qt::PointingHandCursor);
    m_next = new QPushButton(QStringLiteral("下一步"), m_card);
    m_next->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(m_prev);
    btnRow->addStretch();
    btnRow->addWidget(m_next);
    cardLayout->addLayout(btnRow);

    connect(m_prev, &QPushButton::clicked, this, [this]() {
        if (m_page > 0)
            showPage(m_page - 1);
    });

    connect(m_next, &QPushButton::clicked, this, [this]() {
        if (m_page + 1 < m_titles.size())
            showPage(m_page + 1);
        else
            closeGuide();
    });

    connect(m_skip, &QPushButton::clicked, this, &GuideOverlay::closeGuide);

    // ---- 四页文案：剧情目标 -> 键位 -> 探索要点 -> 卡关救济 ----
    m_titles << QStringLiteral("你醒了，灯已经熄了")
             << QStringLiteral("先记住这几个键")
             << QStringLiteral("出门之前")
             << QStringLiteral("卡住了也没关系");

    m_bodies << QStringLiteral(
                    "23:47，你留在实训教室赶项目，回过神时整栋楼已经被自动锁闭。\n"
                    "广播里只有一句：项目验收未通过，解除封锁前不得离开。\n\n"
                    "这一晚你要做三件事：\n"
                    "· 找到门禁卡，先离开教室；\n"
                    "· 和楼里的人聊一聊，弄清封锁的真相；\n"
                    "· 到出口修复那套出错的验收程序。")

             << QStringLiteral(
                    "W A S D / 方向键      移动\n"
                    "E                    和 NPC 对话、和终端交互\n"
                    "F                    靠近走廊的猪时投喂饼干\n"
                    "R                    查看背包里的纸条 / 记录\n"
                    "Tab                  开合左上角背包，悬停道具看用途\n"
                    "H                    卡住了？按 H 向系统求助")

             << QStringLiteral(
                    "· 地上的道具走近会自动捡起；\n"
                    "· 顶部中央的胶囊标签是当前房间名，下面一行是当前目标；\n"
                    "· 走廊最下方那扇门通往出口，出口右上方那台电脑是修复终端；\n"
                    "· 结局共有 4 种，取决于你修好系统时和三个伙伴的关系，\n"
                    "  以及你找到了多少秘密。")

             << QStringLiteral(
                    "· 站在原地 20 秒左右，系统会主动递上一句提醒；\n"
                    "· 任何时候按 H，都能问一句「下一步该做什么」；\n"
                    "· 背包里悬停某个道具，能看到它现在怎么用；\n"
                    "· 密码输错几次后，终端会一步一步放宽提示；\n"
                    "· 走到出口中央的空地时，结局就已经定了。\n\n"
                    "准备好了就出发吧。");

    hide();
}

bool GuideOverlay::shownThisRun()
{
    return g_shownThisRun;
}

void GuideOverlay::showBriefing()
{
    if (g_shownThisRun)
        return;

    g_shownThisRun = true;

    if (parentWidget())
        setGeometry(parentWidget()->rect());

    showPage(0);
    show();
    raise();

    m_next->setFocus();
}

void GuideOverlay::showPage(int index)
{
    if (index < 0 || index >= m_titles.size())
        return;

    m_page = index;

    m_step->setText(QStringLiteral("%1 / %2")
                        .arg(m_page + 1)
                        .arg(m_titles.size()));
    m_title->setText(m_titles.at(m_page));
    m_body->setText(m_bodies.at(m_page));

    m_prev->setVisible(m_page > 0);
    m_next->setText(m_page + 1 < m_titles.size()
                        ? QStringLiteral("下一步")
                        : QStringLiteral("开始探索"));
}

void GuideOverlay::closeGuide()
{
    hide();
    emit finished();
}

void GuideOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    if (parentWidget())
        setGeometry(0, 0, parentWidget()->width(), parentWidget()->height());
}