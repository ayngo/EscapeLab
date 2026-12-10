#include "ui/GuideOverlay.h"

#include "core/ItemArt.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QRadialGradient>
#include <QResizeEvent>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>

namespace {
// 本次运行是否已经弹过开局引导：从结局重新开始时不重复打断
bool g_shownThisRun = false;

const QColor kGold(245, 213, 138);
const QColor kTeal(96, 210, 190);
}

GuideOverlay::GuideOverlay(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("GuideOverlay");
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);

    // 卡片背景由 paintEvent 统一绘制，子控件保持透明
    setStyleSheet(
        "#guideCard { background: transparent; }"
        "#guideTopBar {"
        "  background-color: rgba(255, 255, 255, 6);"
        "  border-bottom: 1px solid rgba(245, 213, 138, 35);"
        "}"
        "#guideSide {"
        "  background-color: rgba(6, 12, 22, 130);"
        "  border-right: 1px solid rgba(145, 169, 200, 40);"
        "}"
        "QLabel#guideKicker {"
        "  color: #60D2BE; font-family: 'Consolas'; font-size: 11px;"
        "}"
        "QLabel#guideStep {"
        "  color: #F5D58A; font-family: 'Consolas'; font-size: 12px;"
        "}"
        "QLabel#guideSideKicker {"
        "  color: #60D2BE; font-family: 'Consolas'; font-size: 10px;"
        "}"
        "QLabel#guideSideName {"
        "  color: #F5D58A; font-size: 15px; font-weight: bold;"
        "}"
        "QLabel#guideSideFoot {"
        "  color: #5F7188; font-family: 'Consolas'; font-size: 10px;"
        "}"
        "QPushButton#guideChapter {"
        "  background: transparent; color: #7E92AD; border: none;"
        "  border-left: 3px solid transparent; text-align: left;"
        "  padding: 10px 12px; font-size: 13px;"
        "}"
        "QPushButton#guideChapter:hover {"
        "  color: #D8E4F2; background-color: rgba(145, 169, 200, 20);"
        "}"
        "QPushButton#guideChapter[active=\"true\"] {"
        "  color: #F5D58A; border-left: 3px solid #F5D58A;"
        "  background-color: rgba(245, 213, 138, 18); font-weight: bold;"
        "}"
        "QLabel#guideIcon {"
        "  background-color: rgba(10, 17, 30, 185);"
        "  border: 1px solid rgba(245, 213, 138, 90);"
        "  border-radius: 10px;"
        "}"
        "QLabel#guideTitle {"
        "  color: #F5D58A; font-size: 26px; font-weight: bold;"
        "}"
        "QLabel#guideSub {"
        "  color: #8FA6C4; font-family: 'Consolas'; font-size: 11px;"
        "}"
        "QLabel#guidePageBig {"
        "  color: rgba(245, 213, 138, 34);"
        "  font-family: 'Consolas'; font-size: 54px; font-weight: bold;"
        "}"
        "#guideBodyPanel {"
        "  background-color: rgba(8, 14, 26, 150);"
        "  border: 1px solid rgba(145, 169, 200, 45);"
        "  border-radius: 8px;"
        "}"
        "QLabel#guideBody { color: #D8DCE8; font-size: 14px; }"
        "QLabel#guideFooter { color: #7E92AD; font-size: 11px; }"
        "QPushButton#guideNext {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "      stop:0 #FFE7AE, stop:1 #E8BE63);"
        "  color: #2a2010; border: 1px solid #FFF0C9; border-radius: 8px;"
        "  padding: 10px 30px; font-size: 15px; font-weight: bold;"
        "}"
        "QPushButton#guideNext:hover { background: #FFF0C9; }"
        "QPushButton#guideNext:pressed { background: #D9AE55; }"
        "QPushButton#guidePrev {"
        "  background-color: rgba(145, 169, 200, 26); color: #D8E4F2;"
        "  border: 1px solid rgba(145, 169, 200, 130);"
        "  border-radius: 8px; padding: 10px 22px; font-size: 14px;"
        "}"
        "QPushButton#guidePrev:hover { border-color: #F5D58A; color: #F5D58A; }"
        "QPushButton#guideSkip {"
        "  background: transparent; color: #7E92AD;"
        "  border: none; padding: 4px 8px; font-size: 12px;"
        "}"
        "QPushButton#guideSkip:hover { color: #60D2BE; }"
        );

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    root->addStretch(1);

    auto *centerRow = new QHBoxLayout();
    centerRow->addStretch(1);

    m_card = new QWidget(this);
    m_card->setObjectName("guideCard");
    m_card->setFixedSize(840, 500);
    centerRow->addWidget(m_card);
    centerRow->addStretch(1);

    root->addLayout(centerRow);
    root->addStretch(1);

    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(0);

    // —— 顶栏：简报编号 + 页码 + 跳过 ——
    auto *topBar = new QWidget(m_card);
    topBar->setObjectName("guideTopBar");
    topBar->setAttribute(Qt::WA_StyledBackground, true);
    topBar->setFixedHeight(56);

    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(28, 0, 28, 0);
    topLayout->setSpacing(12);

    m_kicker = new QLabel(QStringLiteral("ESCAPE LAB // 夜间行动简报"), topBar);
    m_kicker->setObjectName("guideKicker");

    m_step = new QLabel(QStringLiteral(""), topBar);
    m_step->setObjectName("guideStep");
    m_step->setTextFormat(Qt::RichText);

    m_skip = new QPushButton(QStringLiteral("跳过"), topBar);
    m_skip->setObjectName("guideSkip");
    m_skip->setCursor(Qt::PointingHandCursor);
    m_skip->setFocusPolicy(Qt::NoFocus);
    m_skip->setToolTip(QStringLiteral("直接进入游戏（Esc）"));

    topLayout->addWidget(m_kicker);
    topLayout->addStretch(1);
    topLayout->addWidget(m_step);
    topLayout->addWidget(m_skip);

    cardLayout->addWidget(topBar);

    // —— 主体：左侧章节导航 + 右侧内容 ——
    auto *mainRow = new QHBoxLayout();
    mainRow->setContentsMargins(0, 0, 0, 0);
    mainRow->setSpacing(0);

    auto *side = new QWidget(m_card);
    side->setObjectName("guideSide");
    side->setAttribute(Qt::WA_StyledBackground, true);
    side->setFixedWidth(190);

    auto *sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(20, 18, 16, 18);
    sideLayout->setSpacing(6);

    auto *sideKicker = new QLabel(QStringLiteral("CHAPTERS"), side);
    sideKicker->setObjectName("guideSideKicker");

    auto *sideName = new QLabel(QStringLiteral("行动目录"), side);
    sideName->setObjectName("guideSideName");

    sideLayout->addWidget(sideKicker);
    sideLayout->addWidget(sideName);
    sideLayout->addSpacing(10);

    const QStringList chapterNames = {
        QStringLiteral("封锁之夜"),
        QStringLiteral("基本操作"),
        QStringLiteral("探索原则"),
        QStringLiteral("卡关救济")
    };

    for (int i = 0; i < chapterNames.size(); ++i) {
        auto *chapter = new QPushButton(
            QStringLiteral("%1  %2")
                .arg(i + 1, 2, 10, QChar('0'))
                .arg(chapterNames.at(i)),
            side);
        chapter->setObjectName("guideChapter");
        chapter->setCursor(Qt::PointingHandCursor);
        chapter->setFixedHeight(40);
        chapter->setFocusPolicy(Qt::NoFocus);

        connect(chapter, &QPushButton::clicked, this, [this, i]() {
            showPage(i);
        });

        sideLayout->addWidget(chapter);
        m_chapters.append(chapter);
    }

    sideLayout->addStretch(1);

    auto *sideLine = new QFrame(side);
    sideLine->setFixedHeight(1);
    sideLine->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "  stop:0 rgba(145, 169, 200, 100),"
        "  stop:1 rgba(145, 169, 200, 0));"
        );
    sideLayout->addWidget(sideLine);
    sideLayout->addSpacing(6);

    m_progress = new QLabel(QStringLiteral("PROGRESS  1 / 4"), side);
    m_progress->setObjectName("guideSideFoot");

    auto *sideFoot = new QLabel(
        QStringLiteral("ESCAPE LAB\nNIGHT PROTOCOL"), side);
    sideFoot->setObjectName("guideSideFoot");

    sideLayout->addWidget(m_progress);
    sideLayout->addWidget(sideFoot);

    mainRow->addWidget(side);

    auto *content = new QWidget(m_card);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(30, 18, 34, 20);
    contentLayout->setSpacing(8);

    // 标题行：像素图标 + 标题 + 大号页码水印
    auto *titleRow = new QHBoxLayout();
    titleRow->setSpacing(14);

    m_icon = new QLabel(content);
    m_icon->setObjectName("guideIcon");
    m_icon->setFixedSize(54, 54);
    m_icon->setAlignment(Qt::AlignCenter);

    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);

    m_title = new QLabel(QStringLiteral(""), content);
    m_title->setObjectName("guideTitle");
    m_title->setWordWrap(true);

    m_subtitle = new QLabel(QStringLiteral("NIGHT BRIEFING · 行动简报"), content);
    m_subtitle->setObjectName("guideSub");

    titleCol->addWidget(m_title);
    titleCol->addWidget(m_subtitle);

    m_pageBig = new QLabel(QStringLiteral("01"), content);
    m_pageBig->setObjectName("guidePageBig");
    m_pageBig->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_pageBig->setFixedWidth(84);

    titleRow->addWidget(m_icon);
    titleRow->addLayout(titleCol, 1);
    titleRow->addWidget(m_pageBig);
    contentLayout->addLayout(titleRow);

    // 金色渐变分隔线
    auto *line = new QFrame(content);
    line->setFixedHeight(1);
    line->setStyleSheet(
        "background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "  stop:0 rgba(245, 213, 138, 0),"
        "  stop:0.18 rgba(245, 213, 138, 210),"
        "  stop:0.82 rgba(245, 213, 138, 120),"
        "  stop:1 rgba(245, 213, 138, 0));"
        );
    contentLayout->addWidget(line);

    // 正文：内嵌底板按内容自适应高度，避免固定大白框
    auto *bodyPanel = new QWidget(content);
    bodyPanel->setObjectName("guideBodyPanel");
    bodyPanel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);

    auto *bodyLayout = new QVBoxLayout(bodyPanel);
    bodyLayout->setContentsMargins(18, 14, 18, 14);

    m_body = new QLabel(QStringLiteral(""), bodyPanel);
    m_body->setObjectName("guideBody");
    m_body->setTextFormat(Qt::RichText);
    m_body->setWordWrap(true);
    m_body->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_body->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    bodyLayout->addWidget(m_body);

    contentLayout->addStretch(1);
    contentLayout->addWidget(bodyPanel);
    contentLayout->addStretch(1);

    // 底部：快捷键 + 翻页按钮
    auto *footerRow = new QHBoxLayout();
    footerRow->setSpacing(10);

    m_footerHint = new QLabel(
        QStringLiteral("← → 翻页 · Enter 继续 · Esc 跳过"), content);
    m_footerHint->setObjectName("guideFooter");

    m_prev = new QPushButton(QStringLiteral("上一步"), content);
    m_prev->setObjectName("guidePrev");
    m_prev->setCursor(Qt::PointingHandCursor);

    m_next = new QPushButton(QStringLiteral("下一步"), content);
    m_next->setObjectName("guideNext");
    m_next->setCursor(Qt::PointingHandCursor);

    footerRow->addWidget(m_footerHint);
    footerRow->addStretch(1);
    footerRow->addWidget(m_prev);
    footerRow->addWidget(m_next);
    contentLayout->addLayout(footerRow);

    mainRow->addWidget(content, 1);
    cardLayout->addLayout(mainRow, 1);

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

    // 方向键 / Esc 用快捷键拦截，避免焦点在按钮上时被焦点切换吃掉
    auto *prevKey = new QShortcut(QKeySequence(Qt::Key_Left), this);
    prevKey->setContext(Qt::WidgetWithChildrenShortcut);
    connect(prevKey, &QShortcut::activated, this, [this]() {
        if (m_page > 0)
            showPage(m_page - 1);
    });

    auto *nextKey = new QShortcut(QKeySequence(Qt::Key_Right), this);
    nextKey->setContext(Qt::WidgetWithChildrenShortcut);
    connect(nextKey, &QShortcut::activated, this, [this]() {
        if (m_page + 1 < m_titles.size())
            showPage(m_page + 1);
    });

    auto *escKey = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escKey->setContext(Qt::WidgetWithChildrenShortcut);
    connect(escKey, &QShortcut::activated, this, &GuideOverlay::closeGuide);

    // ---- 四页文案：目标 -> 键位 -> 探索原则 -> 卡关方式 ----
    m_titles << QStringLiteral("灯灭了，门也锁了")
             << QStringLiteral("先记住这几个键")
             << QStringLiteral("这栋楼值得多看几眼")
             << QStringLiteral("卡住了也没关系");

    m_bodies << QStringLiteral(
                    "<p style=\"margin:0 0 8px 0;\">"
                    "<span style=\"color:#D8DCE8;\">23:47，实训楼落锁。广播只剩一句：</span></p>"
                    "<p style=\"margin:0 0 10px 0;\">"
                    "<span style=\"color:#F5D58A;\">“项目验收未通过，解除封锁前不得离开。”</span></p>"
                    "<p style=\"margin:0 0 6px 0;\">"
                    "<span style=\"color:#60D2BE;\">这一晚，你要完成三件事：</span></p>"
                    "<p style=\"margin:0 0 3px 0;\"><span style=\"color:#E8EEFA;\">"
                    "◆ 离开这间教室</span></p>"
                    "<p style=\"margin:0 0 3px 0;\"><span style=\"color:#E8EEFA;\">"
                    "◆ 弄清封锁的原因</span></p>"
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#E8EEFA;\">"
                    "◆ 到出口恢复验收程序</span></p>"
                    "<p style=\"margin:0;\"><span style=\"color:#91A9C8;\">"
                    "路线和顺序由你决定。卡住就按 H。</span></p>")

             << QStringLiteral(
                    "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"5\">"
                    "<tr><td width=\"180\"><span style=\"color:#F5D58A;"
                    " font-family:Consolas; font-weight:bold;\">W A S D / 方向键</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">移动</span></td></tr>"
                    "<tr><td><span style=\"color:#F5D58A; font-family:Consolas;"
                    " font-weight:bold;\">E</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">对话 / 终端</span></td></tr>"
                    "<tr><td><span style=\"color:#F5D58A; font-family:Consolas;"
                    " font-weight:bold;\">F</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">使用道具（投喂等）</span></td></tr>"
                    "<tr><td><span style=\"color:#F5D58A; font-family:Consolas;"
                    " font-weight:bold;\">R</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">查看纸条 / 记录</span></td></tr>"
                    "<tr><td><span style=\"color:#F5D58A; font-family:Consolas;"
                    " font-weight:bold;\">Tab</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">背包（悬停看用途）</span></td></tr>"
                    "<tr><td><span style=\"color:#F5D58A; font-family:Consolas;"
                    " font-weight:bold;\">H</span></td>"
                    "<td><span style=\"color:#D8DCE8;\">求助提示</span></td></tr>"
                    "</table>"
                    "<p style=\"margin:6px 0 0 0;\"><span style=\"color:#91A9C8;\">"
                    "靠近可互动的对象时，会浮出提示。</span></p>")

             << QStringLiteral(
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 发光的东西，走近会自动捡起。</span></p>"
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 左下角的目标会随进度更新。</span></p>"
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 门、终端、对话里都可能藏着线索。</span></p>"
                    "<p style=\"margin:0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 你的选择和发现的秘密会改变结局。</span></p>")

             << QStringLiteral(
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 找不到方向时按 H；原地停留也会收到提醒。</span></p>"
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 背包悬停看用法，纸条和记录按 R 阅读。</span></p>"
                    "<p style=\"margin:0 0 8px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 密码卡住时，终端提示会逐级放宽。</span></p>"
                    "<p style=\"margin:0 0 10px 0;\"><span style=\"color:#60D2BE;\">◆</span>"
                    "<span style=\"color:#D8DCE8;\"> 还有没去过的地方，就别急着结束。</span></p>"
                    "<p style=\"margin:0;\"><span style=\"color:#F5D58A;\">"
                    "准备好了，就出发吧。</span></p>");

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

    setFocus();
    m_next->setFocus();
}

void GuideOverlay::showPage(int index)
{
    if (index < 0 || index >= m_titles.size())
        return;

    m_page = index;

    // 顶栏点阵：当前金色，已看过的偏青，未到的暗蓝
    QString dots;
    for (int i = 0; i < m_titles.size(); ++i) {
        const QString color = (i == m_page)
                                  ? QStringLiteral("#F5D58A")
                                  : (i < m_page ? QStringLiteral("#547A6E")
                                                : QStringLiteral("#3F4E66"));
        dots += QStringLiteral("<span style=\"color:%1;\">■</span>").arg(color);

        if (i + 1 < m_titles.size())
            dots += QStringLiteral("&nbsp;");
    }

    m_step->setText(
        QStringLiteral("%1&nbsp;&nbsp;<span style=\"color:#91A9C8;\">%2 / %3</span>")
            .arg(dots)
            .arg(m_page + 1)
            .arg(m_titles.size()));

    m_pageBig->setText(QStringLiteral("%1")
                           .arg(m_page + 1, 2, 10, QChar('0')));
    m_progress->setText(
        QStringLiteral("PROGRESS  %1 / %2")
            .arg(m_page + 1)
            .arg(m_titles.size()));

    // 章节按钮高亮跟随当前页
    for (int i = 0; i < m_chapters.size(); ++i) {
        QPushButton *chapter = m_chapters.at(i);
        chapter->setProperty("active", i == m_page);
        chapter->style()->unpolish(chapter);
        chapter->style()->polish(chapter);
    }

    m_title->setText(m_titles.at(m_page));
    m_body->setText(m_bodies.at(m_page));

    QPixmap iconPix;
    switch (m_page) {
    case 0:
        iconPix = ItemArt::icon(QStringLiteral("key_classroom"), 44);
        break;
    case 1:
        iconPix = ItemArt::bagIcon(40);
        break;
    case 2:
        iconPix = ItemArt::icon(QStringLiteral("lab_password_note"), 44);
        break;
    default:
        iconPix = ItemArt::icon(QStringLiteral("hidden_record"), 44);
        break;
    }
    m_icon->setPixmap(iconPix);

    m_prev->setVisible(m_page > 0);
    m_next->setText(m_page + 1 < m_titles.size()
                        ? QStringLiteral("下一步")
                        : QStringLiteral("开始探索"));

    update();
}

void GuideOverlay::closeGuide()
{
    hide();
    emit finished();
}

void GuideOverlay::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_PageUp:
        if (m_page > 0)
            showPage(m_page - 1);
        return;

    case Qt::Key_Right:
    case Qt::Key_PageDown:
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Space:
        if (m_page + 1 < m_titles.size())
            showPage(m_page + 1);
        else
            closeGuide();
        return;

    case Qt::Key_Escape:
        closeGuide();
        return;

    default:
        break;
    }

    QWidget::keyPressEvent(event);
}

void GuideOverlay::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 夜间背景：沿用开始界面的图，裁切铺满
    QPixmap bg(QStringLiteral(":/assets/backgrounds/start_night.jpg"));

    if (!bg.isNull()) {
        const QPixmap scaled = bg.scaled(
            size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        QRect target(QPoint(0, 0), scaled.size());
        target.moveCenter(rect().center());
        p.drawPixmap(target, scaled);
    } else {
        p.fillRect(rect(), QColor(8, 12, 22));
    }

    // 深蓝压暗，保证卡片突出
    QLinearGradient tint(0, 0, 0, height());
    tint.setColorAt(0.0, QColor(6, 10, 20, 200));
    tint.setColorAt(0.55, QColor(6, 10, 20, 225));
    tint.setColorAt(1.0, QColor(3, 6, 12, 242));
    p.fillRect(rect(), tint);

    // 卡片背后的青色微光
    if (m_card) {
        QRadialGradient glow(m_card->geometry().center(), 480);
        glow.setColorAt(0.0, QColor(96, 210, 190, 28));
        glow.setColorAt(1.0, QColor(96, 210, 190, 0));
        p.fillRect(rect(), glow);
    }

    // 暗角
    QRadialGradient vignette(rect().center(), qMax(width(), height()) * 0.72);
    vignette.setColorAt(0.50, QColor(0, 0, 0, 0));
    vignette.setColorAt(1.00, QColor(0, 0, 0, 175));
    p.fillRect(rect(), vignette);

    // 极淡扫描线，呼应像素夜战风格
    p.setPen(QPen(QColor(220, 240, 255, 7), 1));
    for (int y = 0; y < height(); y += 4)
        p.drawLine(0, y, width(), y);

    if (!m_card)
        return;

    const QRectF r(m_card->geometry());

    // 卡片投影
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 120));
    p.drawRoundedRect(r.translated(0, 10), 16, 16);

    // 深蓝渐变面板 + 金色描边
    QLinearGradient panel(r.topLeft(), r.bottomLeft());
    panel.setColorAt(0.0, QColor(21, 33, 54, 252));
    panel.setColorAt(1.0, QColor(11, 18, 32, 252));
    p.setBrush(panel);
    p.setPen(QPen(kGold, 2));
    p.drawRoundedRect(r.adjusted(1, 1, -1, -1), 14, 14);

    // 内圈细描边
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(245, 213, 138, 55), 1));
    p.drawRoundedRect(r.adjusted(8, 8, -8, -8), 10, 10);

    // 四角像素括号：左上 / 右下金色，右上 / 左下青色
    const qreal inset = 10;
    const qreal len = 22;
    const qreal th = 2;

    auto bracket = [&](const QPointF &origin, qreal dx, qreal dy,
                       const QColor &color) {
        p.setPen(QPen(color, th));
        p.drawLine(origin, origin + QPointF(dx * len, 0));
        p.drawLine(origin, origin + QPointF(0, dy * len));
    };

    bracket(QPointF(r.left() + inset, r.top() + inset),
            1, 1, QColor(245, 213, 138, 210));
    bracket(QPointF(r.right() - inset, r.top() + inset),
            -1, 1, QColor(96, 210, 190, 160));
    bracket(QPointF(r.left() + inset, r.bottom() - inset),
            1, -1, QColor(96, 210, 190, 160));
    bracket(QPointF(r.right() - inset, r.bottom() - inset),
            -1, -1, QColor(245, 213, 138, 210));

    // 角上的小像素点
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(245, 213, 138, 200));
    p.drawRect(QRectF(r.left() + inset + 30, r.top() + inset, 3, 3));
    p.setBrush(QColor(96, 210, 190, 160));
    p.drawRect(QRectF(r.right() - inset - 33, r.top() + inset, 3, 3));
}

void GuideOverlay::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    if (parentWidget())
        setGeometry(0, 0, parentWidget()->width(), parentWidget()->height());
}
