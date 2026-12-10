#include "scenes/StartScene.h"

#include <QApplication>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

StartScene::StartScene(QWidget *parent)
    : QWidget(parent),
      m_startBtn(new QPushButton(QStringLiteral("开始游戏"), this)),
      m_helpBtn(new QPushButton(QStringLiteral("操作说明"), this)),
      m_exitBtn(new QPushButton(QStringLiteral("退出游戏"), this))
{
    setMinimumSize(960, 640);

    const QString btnQss =
        "QPushButton{background:rgba(20,26,40,0.82);color:#e8eefc;"
        "border:1px solid #7f93b8;border-radius:8px;font-size:18px;padding:10px 60px;}"
        "QPushButton:hover{background:rgba(70,110,200,0.9);}";
    for (QPushButton *b : {m_startBtn, m_helpBtn, m_exitBtn})
        b->setStyleSheet(btnQss);

    auto *layout = new QVBoxLayout(this);
    layout->addStretch(5);
    layout->addWidget(m_startBtn, 0, Qt::AlignCenter);
    layout->addSpacing(14);
    layout->addWidget(m_helpBtn, 0, Qt::AlignCenter);
    layout->addSpacing(14);
    layout->addWidget(m_exitBtn, 0, Qt::AlignCenter);
    layout->addStretch(1);

    connect(m_startBtn, &QPushButton::clicked, this, &StartScene::startGame);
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

    QPixmap bg(":/assets/backgrounds/start_night.jpg");
    if (bg.isNull())
        bg = QPixmap(":/assets/backgrounds/lab_hall_b.jpg");

    if (!bg.isNull()) {
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawPixmap(rect(), bg.scaled(size(), Qt::KeepAspectRatioByExpanding,
                                       Qt::SmoothTransformation));
    }

    // 顶部压暗，保证标题读得清
    QLinearGradient topShade(0, 0, 0, height() * 0.75);
    topShade.setColorAt(0.0, QColor(8, 12, 24, 205));
    topShade.setColorAt(0.55, QColor(8, 12, 24, 120));
    topShade.setColorAt(1.0, QColor(8, 12, 24, 0));
    p.fillRect(rect(), topShade);

    const int titleTop = height() / 2 - 190;

    QFont titleFont = p.font();
    titleFont.setPointSize(46);
    titleFont.setBold(true);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 4);

    // 标题投影，像素风文字更立体
    p.setFont(titleFont);
    p.setPen(QColor(4, 8, 16, 190));
    p.drawText(QRect(4, titleTop + 4, width(), 80), Qt::AlignCenter,
               QStringLiteral("逃离实验楼"));

    p.setPen(QColor(240, 246, 255));
    p.drawText(QRect(0, titleTop, width(), 80), Qt::AlignCenter,
               QStringLiteral("逃离实验楼"));

    QFont subFont = p.font();
    subFont.setPointSize(13);
    subFont.setBold(false);
    subFont.setLetterSpacing(QFont::AbsoluteSpacing, 1);
    p.setFont(subFont);
    p.setPen(QColor(168, 196, 232));
    p.drawText(QRect(0, titleTop + 82, width(), 30), Qt::AlignCenter,
               QStringLiteral("ESCAPE THE LAB · 高级语言编程实训小组作品"));

    // 一句剧情引导，让玩家一上来就知道自己在做什么
    QFont introFont = p.font();
    introFont.setPointSize(12);
    p.setFont(introFont);
    p.setPen(QColor(214, 226, 244, 225));
    p.drawText(QRect(0, titleTop + 116, width(), 28), Qt::AlignCenter,
               QStringLiteral("深夜，你被困在综合实验楼里——找到出路，或者找到真相。"));

    // 底部轮播小贴士：在操作条上方，隔一会儿换一条
    if (!m_tips.isEmpty()) {
        QFont tipFont = p.font();
        tipFont.setPointSize(10);
        p.setFont(tipFont);

        const QString prefix = QStringLiteral("小贴士  ");
        const QString body = m_tips.at(m_tipIndex);

        const QFontMetricsF fm(tipFont);
        const qreal pw = fm.horizontalAdvance(prefix);
        const qreal bw = fm.horizontalAdvance(body);
        const qreal x = (width() - pw - bw) / 2.0;
        const qreal y = height() - 104;

        p.setPen(QColor(245, 213, 138, 220));
        p.drawText(QRectF(x, y, pw, 24),
                   Qt::AlignLeft | Qt::AlignVCenter, prefix);
        p.setPen(QColor(196, 212, 236, 225));
        p.drawText(QRectF(x + pw, y, bw, 24),
                   Qt::AlignLeft | Qt::AlignVCenter, body);
    }

    // 底部操作提示条
    const QString hint = QStringLiteral(
        "WASD／方向键 移动 · E 互动 · F 投喂 · R 查看 · Tab 背包 · H 提示 · Enter 开始");
    QFont hintFont = p.font();
    hintFont.setPointSize(10);
    p.setFont(hintFont);

    const QFontMetricsF fm(hintFont);
    const qreal hintW = fm.horizontalAdvance(hint) + 44;
    const QRectF bar((width() - hintW) / 2.0, height() - 62, hintW, 30);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(10, 16, 28, 175));
    p.drawRoundedRect(bar, 15, 15);
    p.setPen(QColor(196, 212, 236));
    p.drawText(bar, Qt::AlignCenter, hint);
}

void StartScene::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}

void StartScene::showHelp() const
{
    QMessageBox box;
    box.setWindowTitle(QStringLiteral("操作与玩法提示"));
    box.setText(QStringLiteral(
        "【操作】\n"
        "W A S D / 方向键    移动\n"
        "E                  和 NPC 对话、使用终端\n"
        "F                  在需要时使用道具（例如投喂）\n"
        "R                  查看背包里的纸条 / 记录\n"
        "Tab                开合左上角背包，悬停道具看用途\n"
        "H                  卡住了？向系统要一句提示\n\n"
        "【目标】\n"
        "先离开教室，探索走廊与实验室，最后到出口恢复验收程序。\n"
        "具体要做什么，左下角的目标会随着进度更新。\n\n"
        "【小技巧】\n"
        "· 多和楼里的伙伴聊聊，对话里的暗示往往比道具更有用；\n"
        "· 地上的东西走近会自动捡起，捡到后记得按 R 读一读；\n"
        "· 结局共有 4 种，取决于你恢复系统时的关系与发现的秘密。"));
    box.setIcon(QMessageBox::Information);
    box.exec();
}
