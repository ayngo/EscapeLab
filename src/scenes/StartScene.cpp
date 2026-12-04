#include "scenes/StartScene.h"

#include <QApplication>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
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

    // 回车/空格直接开始，避免玩家在开始界面卡住
    m_startBtn->setDefault(true);
    m_startBtn->setFocus();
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

    // 底部操作提示条
    const QString hint = QStringLiteral(
        "WASD / 方向键  移动      E  互动      Enter  开始游戏");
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
    box.setWindowTitle(QStringLiteral("操作说明"));
    box.setText(QStringLiteral(
        "移动：W A S D 或 方向键\n"
        "交互：靠近 NPC 后按 E 键\n"
        "目标：探索房间、收集道具、破解谜题，修复系统并逃离实验楼。\n"
        "绿色门洞可通往其他房间。"));
    box.setIcon(QMessageBox::Information);
    box.exec();
}
