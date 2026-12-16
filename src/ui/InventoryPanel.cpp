#include "ui/InventoryPanel.h"

#include <QEvent>
#include <QMouseEvent>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QProgressBar>

#include "core/GameState.h"
#include "core/AudioManager.h"

namespace {
// 左上角小图标尺寸
const int ICON_SIZE = 44;

QString itemIconPath(const QString &itemId)
{
    if (itemId == QStringLiteral("key_classroom")
        || itemId == QStringLiteral("cookie")
        || itemId == QStringLiteral("lab_password_note")
        || itemId == QStringLiteral("hidden_record"))
        return QStringLiteral(":/assets/inventory/%1.png").arg(itemId);
    return QString();
}
}

InventoryPanel::InventoryPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("InventoryPanel");

    setAttribute(Qt::WA_StyledBackground, true);

    // 这个外层容器只负责摆图标，本身不画背景
    setStyleSheet("#InventoryPanel { background: transparent; }");

    // —— 小背包图标（可点击）——
    m_icon = new QLabel(this);
    m_icon->setAlignment(Qt::AlignCenter);
    m_icon->setFixedSize(ICON_SIZE, ICON_SIZE);
    m_icon->move(0, 0);
    m_icon->setCursor(Qt::PointingHandCursor);
    m_icon->setToolTip(QStringLiteral("背包（Tab）"));
    m_icon->setPixmap(QPixmap(QStringLiteral(":/assets/inventory/backpack.png"))
                          .scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_icon->setStyleSheet(
        "QLabel {"
        "  background-color: rgba(15, 24, 42, 220);"
        "  border: 2px solid #91A9C8;"
        "  border-radius: 10px;"
        "}"
        );
    m_icon->installEventFilter(this);

    // —— 数量角标 ——
    m_badge = new QLabel("0", this);
    m_badge->setAlignment(Qt::AlignCenter);
    m_badge->setFixedSize(18, 18);
    m_badge->move(ICON_SIZE - 12, -4);
    m_badge->setStyleSheet(
        "QLabel {"
        "  background-color: #E06666;"
        "  color: white;"
        "  border-radius: 9px;"
        "  font-size: 11px;"
        "  font-weight: bold;"
        "}"
        );
    m_badge->hide();

    auto makeSidebarIcon = [this](const QString &symbol, const QString &tip, int y) {
        auto *icon = new QLabel(symbol, this);
        icon->setAlignment(Qt::AlignCenter);
        icon->setFixedSize(ICON_SIZE, ICON_SIZE);
        icon->move(0, y);
        icon->setCursor(Qt::PointingHandCursor);
        icon->setToolTip(tip);
        icon->setStyleSheet(
            "QLabel { background-color: rgba(15, 24, 42, 230); color: #F5D58A;"
            " border: 2px solid #91A9C8; border-radius: 10px;"
            " font-size: 25px; font-weight: bold; }"
            "QLabel:hover { background-color: #344967; border-color: #F5D58A; }"
        );
        icon->installEventFilter(this);
        return icon;
    };
    m_achievementIcon = makeSidebarIcon(QStringLiteral("★"),
                                        QStringLiteral("结局成就"), 58);
    m_affinityIcon = makeSidebarIcon(QStringLiteral("♥"),
                                     QStringLiteral("NPC 好感查询"), 116);
    m_restartIcon = new QLabel(QStringLiteral("重启"), this);
    m_restartIcon->setAlignment(Qt::AlignCenter);
    m_restartIcon->setFixedSize(ICON_SIZE, ICON_SIZE);
    m_restartIcon->move(0, 174);
    m_restartIcon->setCursor(Qt::PointingHandCursor);
    m_restartIcon->setToolTip(QStringLiteral("重启游戏并清空全部结局成就"));
    m_restartIcon->setStyleSheet(
        "QLabel { background-color: rgba(37, 24, 38, 235); color: #FFD8CF;"
        " border: 2px solid #C98277; border-radius: 10px;"
        " font-size: 14px; font-weight: bold; }"
        "QLabel:hover { background-color: #694147; border-color: #FFB9A7; }"
    );
    m_restartIcon->installEventFilter(this);

    // —— 弹出的物品列表（默认隐藏）——
    // 父级直接用 viewport（this 的父控件），避免被 44x44 的图标容器裁剪
    m_popup = new QWidget(parentWidget());
    m_popup->setObjectName("InvPopup");
    m_popup->setStyleSheet(
        "#InvPopup {"
        "  background-color: rgba(15, 24, 42, 245);"
        "  border: 2px solid #91A9C8;"
        "  border-radius: 10px;"
        "}"
        );

    auto *popupLayout = new QVBoxLayout(m_popup);
    popupLayout->setContentsMargins(12, 10, 12, 10);
    popupLayout->setSpacing(4);

    auto *title = new QLabel("背包（悬停查看用途）", m_popup);
    title->setStyleSheet(
        "font-size: 15px; font-weight: bold; color: #F5D58A;"
        );
    popupLayout->addWidget(title);

    // 条目容器：每个道具一行，悬停该行显示用途/用法
    m_listBox = new QWidget(m_popup);
    auto *boxLayout = new QVBoxLayout(m_listBox);
    boxLayout->setContentsMargins(0, 0, 0, 0);
    boxLayout->setSpacing(2);
    popupLayout->addWidget(m_listBox);

    // —— 悬停提示气泡（默认隐藏）——
    m_tip = new QLabel(parentWidget());
    m_tip->setObjectName("InvTip");
    m_tip->setWordWrap(true);
    m_tip->setStyleSheet(
        "#InvTip {"
        "  background-color: rgba(20, 30, 52, 250);"
        "  border: 2px solid #F5D58A;"
        "  border-radius: 8px;"
        "  color: #E8D9A8;"
        "  font-size: 13px;"
        "  padding: 8px 10px;"
        "}"
        );
    m_tip->hide();

    m_popup->hide();

    m_achievementPopup = new QWidget(parentWidget());
    m_achievementPopup->setObjectName(QStringLiteral("AchievementPopup"));
    m_achievementPopup->setAttribute(Qt::WA_StyledBackground, true);
    m_achievementPopup->setStyleSheet(
        "#AchievementPopup { background: rgba(15, 24, 42, 248);"
        " border: 2px solid #D2AD72; border-radius: 10px; }"
    );
    auto *achievementLayout = new QVBoxLayout(m_achievementPopup);
    achievementLayout->setContentsMargins(14, 12, 14, 12);
    achievementLayout->setSpacing(7);
    auto *achievementTitle = new QLabel(QStringLiteral("结局成就 · 0 / 4"), m_achievementPopup);
    achievementTitle->setObjectName(QStringLiteral("achievementTitle"));
    achievementTitle->setStyleSheet("color: #F5D58A; font-size: 17px; font-weight: bold;");
    achievementLayout->addWidget(achievementTitle);
    m_achievementList = new QWidget(m_achievementPopup);
    auto *achievementListLayout = new QVBoxLayout(m_achievementList);
    achievementListLayout->setContentsMargins(0, 0, 0, 0);
    achievementListLayout->setSpacing(5);
    achievementLayout->addWidget(m_achievementList);
    m_achievementPopup->hide();

    m_affinityPopup = new QWidget(parentWidget());
    m_affinityPopup->setObjectName(QStringLiteral("AffinityPopup"));
    m_affinityPopup->setAttribute(Qt::WA_StyledBackground, true);
    m_affinityPopup->setStyleSheet(
        "#AffinityPopup { background: rgba(15, 24, 42, 248);"
        " border: 2px solid #D2AD72; border-radius: 10px; }"
    );
    auto *affinityLayout = new QVBoxLayout(m_affinityPopup);
    affinityLayout->setContentsMargins(16, 13, 16, 13);
    affinityLayout->setSpacing(9);
    auto *affinityTitle = new QLabel(QStringLiteral("伙伴好感"), m_affinityPopup);
    affinityTitle->setStyleSheet("color: #F5D58A; font-size: 17px; font-weight: bold;");
    affinityLayout->addWidget(affinityTitle);
    for (const QString &name : {QStringLiteral("奶蛙"), QStringLiteral("豆包"),
                                QStringLiteral("猪")}) {
        auto *row = new QWidget(m_affinityPopup);
        auto *rowLayout = new QVBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(3);
        auto *line = new QHBoxLayout;
        auto *nameLabel = new QLabel(name, row);
        nameLabel->setStyleSheet("color: #E3EAF5; font-size: 14px;");
        auto *valueLabel = new QLabel(row);
        valueLabel->setAlignment(Qt::AlignRight);
        valueLabel->setStyleSheet("color: #F5D58A; font-size: 14px;");
        line->addWidget(nameLabel);
        line->addWidget(valueLabel, 1);
        rowLayout->addLayout(line);
        auto *bar = new QProgressBar(row);
        bar->setRange(0, 100);
        bar->setTextVisible(false);
        bar->setFixedHeight(10);
        bar->setStyleSheet(
            "QProgressBar { background: #32435A; border: none; border-radius: 5px; }"
            "QProgressBar::chunk { background: #EAC17D; border-radius: 5px; }"
        );
        rowLayout->addWidget(bar);
        affinityLayout->addWidget(row);
        m_affinityBars.append(bar);
        m_affinityValues.append(valueLabel);
    }
    m_affinityPopup->hide();

    // 背包一变就刷新
    connect(
        GameState::instance(),
        &GameState::itemChanged,
        this,
        &InventoryPanel::refresh
        );
    connect(GameState::instance(), &GameState::achievementChanged,
            this, &InventoryPanel::refreshAchievements);
    connect(GameState::instance(), &GameState::affinityChanged,
            this, &InventoryPanel::refreshAffinity);

    refresh();
    refreshAchievements();
    refreshAffinity();
}

void InventoryPanel::refresh()
{
    const QStringList items = GameState::instance()->inventory();

    // 角标数量
    if (items.isEmpty()) {
        m_badge->hide();
    } else {
        m_badge->setText(QString::number(items.size()));
        m_badge->show();
        m_badge->raise();
    }

    // 清空旧条目
    QLayoutItem *child;
    while ((child = m_listBox->layout()->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    if (items.isEmpty()) {
        auto *empty = new QLabel("（空）", m_listBox);
        empty->setStyleSheet("font-size: 13px; color: white;");
        m_listBox->layout()->addWidget(empty);
        return;
    }

    // 每条道具一个可悬停行：悬停显示用途/用法，移开只留道具名
    for (const QString &itemId : items) {
        auto *row = new QLabel(m_listBox);
        row->setTextFormat(Qt::RichText);
        const QString iconPath = itemIconPath(itemId);
        row->setText(iconPath.isEmpty()
                         ? itemName(itemId).toHtmlEscaped()
                         : QStringLiteral("<img src=\"%1\" width=\"26\" height=\"26\"> &nbsp;%2")
                               .arg(iconPath, itemName(itemId).toHtmlEscaped()));
        row->setMinimumHeight(32);
        row->setStyleSheet(
            "QLabel {"
            "  font-size: 13px; color: white; padding: 3px 4px;"
            "  border-radius: 6px;"
            "}"
            "QLabel:hover { background-color: rgba(145,169,200,60); }"
            );

        const QString tipText = itemTip(itemId);

        // 悬停：显示提示气泡；离开：隐藏
        row->installEventFilter(this);
        row->setProperty("invTip", tipText);

        m_listBox->layout()->addWidget(row);
    }
}

void InventoryPanel::refreshAchievements()
{
    QLayoutItem *child;
    while ((child = m_achievementList->layout()->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    struct Entry { QString id; QString title; QString hint; };
    const QList<Entry> entries = {
        {QStringLiteral("true"), QStringLiteral("黎明之前"),
         QStringLiteral("达成 TRUE END：揭开实验楼的全部秘密")},
        {QStringLiteral("special"), QStringLiteral("特别的搭档"),
         QStringLiteral("达成 SPECIAL END：与一位伙伴建立羁绊")},
        {QStringLiteral("good"), QStringLiteral("成功逃离"),
         QStringLiteral("达成 GOOD END：修复系统并离开")},
        {QStringLiteral("bad"), QStringLiteral("未完成的项目"),
         QStringLiteral("达成 BAD END：提交失败")}
    };

    int unlockedCount = 0;
    for (const Entry &entry : entries) {
        const bool unlocked = GameState::instance()->hasAchievement(entry.id);
        unlockedCount += unlocked ? 1 : 0;

        auto *row = new QWidget(m_achievementList);
        row->setObjectName(QStringLiteral("achievementRow"));
        row->setAttribute(Qt::WA_StyledBackground, true);
        row->setStyleSheet(unlocked
            ? "#achievementRow { background: #33465F; border: 1px solid #D2AD72; border-radius: 7px; }"
            : "#achievementRow { background: #252E3C; border: 1px solid #526071; border-radius: 7px; }");
        auto *line = new QHBoxLayout(row);
        line->setContentsMargins(10, 6, 10, 6);
        line->setSpacing(10);
        auto *medal = new QLabel(unlocked ? QStringLiteral("★") : QStringLiteral("◇"), row);
        medal->setStyleSheet(unlocked
            ? "color: #F5D58A; font-size: 23px;"
            : "color: #87919E; font-size: 23px;");
        line->addWidget(medal);

        auto *textBox = new QWidget(row);
        auto *textLayout = new QVBoxLayout(textBox);
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(1);
        auto *title = new QLabel(entry.title, textBox);
        title->setStyleSheet(unlocked
            ? "color: #FBE5B8; font-size: 14px; font-weight: bold;"
            : "color: #9AA5B3; font-size: 14px; font-weight: bold;");
        auto *hint = new QLabel(entry.hint, textBox);
        hint->setStyleSheet(unlocked
            ? "color: #DAE5F2; font-size: 11px;"
            : "color: #74808E; font-size: 11px;");
        textLayout->addWidget(title);
        textLayout->addWidget(hint);
        line->addWidget(textBox, 1);
        m_achievementList->layout()->addWidget(row);
    }

    if (auto *title = m_achievementPopup->findChild<QLabel *>(
            QStringLiteral("achievementTitle")))
        title->setText(QStringLiteral("结局成就 · %1 / 4").arg(unlockedCount));
}

void InventoryPanel::refreshAffinity()
{
    const QStringList ids = {GameState::NAIWA, GameState::DOUBAO, GameState::PIG};
    for (int i = 0; i < ids.size(); ++i) {
        const int value = GameState::instance()->affinity(ids[i]);
        m_affinityBars[i]->setValue(value);
        m_affinityValues[i]->setText(QStringLiteral("%1 / 100").arg(value));
    }
}

void InventoryPanel::toggleList()
{
    AudioManager::instance()->playEffect(QStringLiteral("click"));
    m_achievementPopup->hide();
    m_affinityPopup->hide();
    m_achievementsOpen = false;
    m_affinityOpen = false;
    m_open = !m_open;

    if (m_open) {
        updatePopupGeometry();
        m_popup->show();
        m_popup->raise();
    } else {
        m_popup->hide();
        m_tip->hide();
    }
}

void InventoryPanel::toggleAchievements()
{
    AudioManager::instance()->playEffect(QStringLiteral("click"));
    m_popup->hide();
    m_affinityPopup->hide();
    m_tip->hide();
    m_open = false;
    m_affinityOpen = false;
    m_achievementsOpen = !m_achievementsOpen;
    if (m_achievementsOpen) {
        updatePopupGeometry();
        m_achievementPopup->show();
        m_achievementPopup->raise();
    } else {
        m_achievementPopup->hide();
    }
}

void InventoryPanel::toggleAffinity()
{
    AudioManager::instance()->playEffect(QStringLiteral("click"));
    m_popup->hide();
    m_achievementPopup->hide();
    m_tip->hide();
    m_open = false;
    m_achievementsOpen = false;
    m_affinityOpen = !m_affinityOpen;
    if (m_affinityOpen) {
        refreshAffinity();
        updatePopupGeometry();
        m_affinityPopup->show();
        m_affinityPopup->raise();
    } else {
        m_affinityPopup->hide();
    }
}

void InventoryPanel::updatePopupGeometry()
{
    // 弹出框贴着图标右下方，按物品数量留足图片行的空间。
    const int x = 12 + ICON_SIZE + 8;
    const int y = 12;
    m_popup->setGeometry(x, y, 220,
                         qMax(92, 52 + GameState::instance()->inventory().size() * 36));
    m_achievementPopup->setGeometry(x, y + 40, 392, 304);
    m_affinityPopup->setGeometry(x, y + 96, 300, 236);
}

bool InventoryPanel::eventFilter(QObject *watched, QEvent *event)
{
    // 背包图标点击：开合列表
    if (watched == m_icon && event->type() == QEvent::MouseButtonRelease) {
        toggleList();
        return true;
    }
    if (watched == m_achievementIcon && event->type() == QEvent::MouseButtonRelease) {
        toggleAchievements();
        return true;
    }
    if (watched == m_affinityIcon && event->type() == QEvent::MouseButtonRelease) {
        toggleAffinity();
        return true;
    }
    if (watched == m_restartIcon && event->type() == QEvent::MouseButtonRelease) {
        AudioManager::instance()->playEffect(QStringLiteral("click"));
        emit resetProgressRequested();
        return true;
    }

    // 道具行悬停：显示/隐藏用途提示气泡
    if (watched->property("invTip").isValid()) {
        if (event->type() == QEvent::Enter) {
            const QString text = watched->property("invTip").toString();
            m_tip->setText(text);
            m_tip->adjustSize();

            // 气泡放在条目右侧，避免盖住列表
            QLabel *row = qobject_cast<QLabel *>(watched);
            if (row) {
                const QPoint gp = row->mapToGlobal(QPoint(0, 0));
                const QWidget *par = parentWidget();
                if (par) {
                    const QPoint local = par->mapFromGlobal(gp);
                    m_tip->move(local.x() + row->width() + 10, local.y());
                }
            }
            m_tip->show();
            m_tip->raise();
            return true;
        }

        if (event->type() == QEvent::Leave) {
            m_tip->hide();
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}

QString InventoryPanel::itemName(const QString &itemId)
{
    if (itemId == QStringLiteral("key_classroom"))
        return QStringLiteral("门禁卡");

    if (itemId == QStringLiteral("cookie"))
        return QStringLiteral("饼干");

    if (itemId == QStringLiteral("lab_password_note"))
        return QStringLiteral("密码纸条");

    if (itemId == QStringLiteral("hidden_record"))
        return QStringLiteral("隐藏记录");

    return itemId;
}

QString InventoryPanel::itemTip(const QString &itemId)
{
    if (itemId == QStringLiteral("key_classroom"))
        return QStringLiteral("门禁卡\n用途：打开实训教室通往走廊的门。\n用法：走到教室门口自动开门。");

    if (itemId == QStringLiteral("cookie"))
        return QStringLiteral("饼干\n用途：喂给走廊的猪，换取隐藏线索。\n用法：靠近猪按 F 投喂。");

    if (itemId == QStringLiteral("lab_password_note"))
        return QStringLiteral("密码纸条\n用途：写着一段验收程序的 for 循环源码。\n用法：按 R 查看纸条；结合豆包的提示，从循环里找出管理员密码，再到出口终端按 E 输入。");

    if (itemId == QStringLiteral("hidden_record"))
        return QStringLiteral("隐藏记录\n用途：揭示实验楼封锁的真正原因。\n用法：按 R 查看内容。");

    return QString();
}
