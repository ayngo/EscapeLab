#include "scenes/StartScene.h"

#include <QApplication>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {
struct MenuPosition {
    int top;
    int buttonX;
    int buttonWidth;
};

MenuPosition menuPosition(const QSize &size)
{
    const int buttonWidth = qMin(300, size.width() - 80);
    return {qMax(64, (size.height() - 500) / 2),
            (size.width() - buttonWidth) / 2, buttonWidth};
}
}

StartScene::StartScene(QWidget *parent)
    : QWidget(parent),
      m_startBtn(new QPushButton(QStringLiteral("开始游戏"), this)),
      m_helpBtn(new QPushButton(QStringLiteral("操作说明"), this)),
      m_exitBtn(new QPushButton(QStringLiteral("退出游戏"), this))
{
    setMinimumSize(960, 640);

    m_startBtn->setStyleSheet(
        "QPushButton { background: #E2BC7C; color: #172238;"
        " border: 1px solid #F2D49D; border-radius: 9px;"
        " font-size: 18px; font-weight: bold; }"
        "QPushButton:hover { background: #F5D69C; }"
        "QPushButton:pressed { background: #C99C5B; }"
    );
    const QString secondaryStyle =
        "QPushButton { background: rgba(17, 28, 46, 220); color: #E4ECF8;"
        " border: 1px solid #7B91AF; border-radius: 9px;"
        " font-size: 16px; }"
        "QPushButton:hover { background: #344967; border-color: #D9B77C; }";
    m_helpBtn->setStyleSheet(secondaryStyle);
    m_exitBtn->setStyleSheet(secondaryStyle);
    positionMenu();

    connect(m_startBtn, &QPushButton::clicked, this, &StartScene::showIntro);
    connect(m_helpBtn, &QPushButton::clicked, this, &StartScene::showHelp);
    connect(m_exitBtn, &QPushButton::clicked, qApp, &QApplication::quit);

    // 按钮上也留一句轻提示，鼠标停上去就能确认
    m_startBtn->setToolTip(QStringLiteral("回车也可以开始（首次开局会先看一段引导）"));
    m_helpBtn->setToolTip(QStringLiteral("完整按键、玩法与结局提示"));
    m_exitBtn->setToolTip(QStringLiteral("退出游戏"));

    // 回车/空格直接开始，避免玩家在开始界面卡住
    m_startBtn->setDefault(true);
    m_startBtn->setFocus();

    // —— 底部轮播小贴士：先教最容易被忽略的几件事 ——
    m_tips = {
        QStringLiteral("地上的道具走近就会自动捡起，不用按任何键。"),
        QStringLiteral("和 NPC 聊天时，不同回答会改变好感度，也会影响结局。"),
        QStringLiteral("捡到看不懂的纸条时按 R 再读一遍，线索往往藏在细节里。"),
        QStringLiteral("卡住了？按 H 随时向系统要一句提示，站着不动也会自动提醒。"),
        QStringLiteral("左下角会一直显示当前目标；按 Tab 打开背包，悬停道具看用途。")
    };

    m_tipTimer = new QTimer(this);
    m_tipTimer->setInterval(5200);
    connect(m_tipTimer, &QTimer::timeout, this, [this]() {
        if (m_tips.isEmpty())
            return;
        m_tipIndex = (m_tipIndex + 1) % m_tips.size();
        update();
    });
    m_tipTimer->start();
}

void StartScene::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter p(this);

    QPixmap bg(":/assets/backgrounds/start_user.jpg");
    if (bg.isNull())
        bg = QPixmap(":/assets/backgrounds/lab_hall_b.jpg");

    if (!bg.isNull()) {
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QPixmap cover = bg.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                        Qt::SmoothTransformation);
        p.drawPixmap((width() - cover.width()) / 2,
                     (height() - cover.height()) / 2, cover);
    }

    // 居中排版时给照片铺一层轻微暗角，保证文字对比度。
    QLinearGradient shade(0, 0, 0, height());
    shade.setColorAt(0.0, QColor(8, 16, 29, 198));
    shade.setColorAt(0.55, QColor(8, 16, 29, 118));
    shade.setColorAt(1.0, QColor(8, 16, 29, 74));
    p.fillRect(rect(), shade);

    const MenuPosition pos = menuPosition(size());
    const int textWidth = qMin(720, width() - 80);
    const int textX = (width() - textWidth) / 2;
    p.setPen(QPen(QColor(226, 187, 117), 3));
    p.drawLine(width() / 2 - 25, pos.top - 16,
               width() / 2 + 25, pos.top - 16);

    QFont titleFont = p.font();
    titleFont.setPointSize(40);
    titleFont.setBold(true);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 2);

    p.setFont(titleFont);
    p.setPen(QColor(4, 8, 16, 185));
    p.drawText(QRect(textX + 2, pos.top + 3, textWidth, 68), Qt::AlignCenter,
               QStringLiteral("逃离实验楼"));
    p.setPen(QColor(244, 248, 255));
    p.drawText(QRect(textX, pos.top, textWidth, 68), Qt::AlignCenter,
               QStringLiteral("逃离实验楼"));

    QFont introFont = p.font();
    introFont.setPointSize(14);
    introFont.setBold(false);
    introFont.setLetterSpacing(QFont::AbsoluteSpacing, 0);
    p.setFont(introFont);
    p.setPen(QColor(216, 225, 238));
    p.drawText(QRect(textX, pos.top + 101, textWidth, 62),
               Qt::AlignCenter,
               QStringLiteral("深夜，你被困在综合实验楼。\n找到出路，或者找到真相。"));

    if (!m_tips.isEmpty()) {
        QFont tipFont = p.font();
        tipFont.setPointSize(10);
        p.setFont(tipFont);
        p.setPen(QColor(196, 212, 236));
        p.drawText(QRect(textX, pos.top + 405, textWidth, 28),
                   Qt::AlignCenter, m_tips.at(m_tipIndex));
    }
    p.setPen(QPen(QColor(216, 225, 238, 95), 1));
    p.drawLine(width() / 2 - 150, pos.top + 442,
               width() / 2 + 150, pos.top + 442);
    QFont hintFont = p.font();
    hintFont.setPointSize(10);
    p.setFont(hintFont);
    p.setPen(QColor(195, 210, 228));
    p.drawText(QRect(textX, pos.top + 454, textWidth, 28),
               Qt::AlignCenter,
               QStringLiteral("WASD / 方向键 移动 · E 互动 · Tab 背包 · H 提示"));
}

void StartScene::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    positionMenu();
    update();
}

void StartScene::positionMenu()
{
    const MenuPosition pos = menuPosition(size());
    m_startBtn->setGeometry(pos.buttonX, pos.top + 218, pos.buttonWidth, 52);
    m_helpBtn->setGeometry(pos.buttonX, pos.top + 282, pos.buttonWidth, 48);
    m_exitBtn->setGeometry(pos.buttonX, pos.top + 342, pos.buttonWidth, 48);
}

void StartScene::showIntro()
{
    emit startGame();
}

void StartScene::showHelp()
{
    QDialog help(this);
    help.setObjectName(QStringLiteral("helpDialog"));
    help.setWindowTitle(QStringLiteral("操作说明"));
    help.setModal(true);
    help.setFixedWidth(540);
    help.setStyleSheet(
        "QDialog#helpDialog { background: #101b30; border: 2px solid #d2ad72; }"
        "QLabel#helpTitle { color: #f5d58a; font-size: 25px; font-weight: bold; }"
        "QLabel#helpSub { color: #a9bfdc; font-size: 13px; }"
        "QLabel#helpKey { color: #f5d58a; background: #293e56;"
        " border: 1px solid #8098b2; border-radius: 6px;"
        " padding: 7px 10px; font-size: 14px; font-weight: bold; }"
        "QLabel#helpAction { color: #e3eaf5; font-size: 15px; }"
        "QLabel#helpGoal { color: #dce9fa; background: #263b52;"
        " border-left: 3px solid #d2ad72; border-radius: 5px;"
        " padding: 14px; font-size: 14px; }"
        "QPushButton { background: #d2ad72; color: #182236; border: none;"
        " border-radius: 8px; padding: 10px 28px; font-size: 16px;"
        " font-weight: bold; }"
        "QPushButton:hover { background: #f5d58a; }"
    );

    auto *layout = new QVBoxLayout(&help);
    layout->setContentsMargins(32, 28, 32, 28);
    layout->setSpacing(13);
    auto *title = new QLabel(QStringLiteral("操作说明"), &help);
    title->setObjectName(QStringLiteral("helpTitle"));
    layout->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("探索实验楼 · 收集线索 · 找到出口"), &help);
    sub->setObjectName(QStringLiteral("helpSub"));
    layout->addWidget(sub);
    layout->addSpacing(8);

    auto addControl = [&](const QString &key, const QString &action) {
        auto *row = new QHBoxLayout;
        row->setSpacing(14);
        auto *keyLabel = new QLabel(key, &help);
        keyLabel->setObjectName(QStringLiteral("helpKey"));
        keyLabel->setAlignment(Qt::AlignCenter);
        keyLabel->setMinimumWidth(116);
        auto *actionLabel = new QLabel(action, &help);
        actionLabel->setObjectName(QStringLiteral("helpAction"));
        row->addWidget(keyLabel);
        row->addWidget(actionLabel, 1);
        layout->addLayout(row);
    };
    addControl(QStringLiteral("WASD / ↑↓←→"), QStringLiteral("移动人物"));
    addControl(QStringLiteral("E"), QStringLiteral("靠近 NPC 或物体后互动"));
    addControl(QStringLiteral("Tab"), QStringLiteral("查看背包与道具"));

    layout->addSpacing(8);
    auto *goal = new QLabel(
        QStringLiteral("探索房间并破解谜题。靠近道具可自动拾取；绿色门洞可以通往其他房间。"),
        &help);
    goal->setObjectName(QStringLiteral("helpGoal"));
    goal->setWordWrap(true);
    layout->addWidget(goal);

    auto *close = new QPushButton(QStringLiteral("明白了"), &help);
    close->setDefault(true);
    layout->addWidget(close, 0, Qt::AlignRight);
    connect(close, &QPushButton::clicked, &help, &QDialog::accept);
    help.exec();
}
