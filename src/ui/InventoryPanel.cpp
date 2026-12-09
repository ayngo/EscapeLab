#include "ui/InventoryPanel.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

#include "core/GameState.h"
#include "core/ItemArt.h"

namespace {
// 左上角小图标尺寸
const int ICON_SIZE = 44;
// 列表里每行道具图标的尺寸
const int ROW_ICON = 26;
}

InventoryPanel::InventoryPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("InventoryPanel");

    setAttribute(Qt::WA_StyledBackground, true);

    // 这个外层容器只负责摆图标，本身不画背景
    setStyleSheet("#InventoryPanel { background: transparent; }");

    // —— 小背包图标（可点击，手绘背包，不再用文字）——
    m_icon = new QLabel(this);
    m_icon->setAlignment(Qt::AlignCenter);
    m_icon->setFixedSize(ICON_SIZE, ICON_SIZE);
    m_icon->setPixmap(ItemArt::bagIcon(28));
    m_icon->move(0, 0);
    m_icon->setCursor(Qt::PointingHandCursor);
    m_icon->setToolTip(QStringLiteral("背包（Tab）"));
    m_icon->setStyleSheet(
        "QLabel {"
        "  background-color: rgba(15, 24, 42, 220);"
        "  border: 2px solid #91A9C8;"
        "  border-radius: 10px;"
        "}"
        );
    m_icon->installEventFilter(this);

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
        "#invRow { border-radius: 6px; }"
        "#invRow:hover { background-color: rgba(145, 169, 200, 60); }"
        );

    auto *popupLayout = new QVBoxLayout(m_popup);
    popupLayout->setContentsMargins(12, 10, 12, 10);
    popupLayout->setSpacing(6);

    auto *titleRow = new QHBoxLayout();
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(8);

    auto *titleIcon = new QLabel(m_popup);
    titleIcon->setPixmap(ItemArt::bagIcon(20));
    titleIcon->setFixedSize(20, 20);

    m_title = new QLabel(QStringLiteral("背包"), m_popup);
    m_title->setStyleSheet(
        "font-size: 15px; font-weight: bold; color: #F5D58A;"
        );

    titleRow->addWidget(titleIcon);
    titleRow->addWidget(m_title);
    titleRow->addStretch();
    popupLayout->addLayout(titleRow);

    // 细分割线，和卡片描边风格统一
    auto *line = new QWidget(m_popup);
    line->setFixedHeight(1);
    line->setStyleSheet("background-color: rgba(145, 169, 200, 90);");
    popupLayout->addWidget(line);

    // 条目容器：每个道具一行（图标 + 名称），悬停该行显示用途/用法
    m_listBox = new QWidget(m_popup);
    auto *boxLayout = new QVBoxLayout(m_listBox);
    boxLayout->setContentsMargins(0, 0, 0, 0);
    boxLayout->setSpacing(2);
    popupLayout->addWidget(m_listBox);

    auto *footer = new QLabel(m_popup);
    footer->setWordWrap(true);
    footer->setStyleSheet("font-size: 11px; color: #91A9C8;");
    m_footer = footer;
    popupLayout->addWidget(footer);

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

    // 背包一变就刷新
    connect(
        GameState::instance(),
        &GameState::itemChanged,
        this,
        &InventoryPanel::refresh
        );

    refresh();
}

void InventoryPanel::refresh()
{
    const QStringList items = GameState::instance()->inventory();

    // 角标数量
    m_title->setText(QStringLiteral("背包 · %1 件").arg(items.size()));

    // 底部提示跟着当前道具走：直接告诉玩家"手上这个东西现在能干嘛"
    if (m_footer) {
        if (GameState::instance()->hasItem(QStringLiteral("lab_password_note")))
            m_footer->setText(QStringLiteral("密码纸条：按 R 查看代码，再推管理员密码"));
        else if (GameState::instance()->hasItem(QStringLiteral("cookie")))
            m_footer->setText(QStringLiteral("饼干：靠近走廊的猪按 F 投喂"));
        else if (GameState::instance()->hasItem(QStringLiteral("hidden_record")))
            m_footer->setText(QStringLiteral("隐藏记录：按 R 阅读上面的内容"));
        else if (GameState::instance()->hasItem(QStringLiteral("key_classroom")))
            m_footer->setText(QStringLiteral("门禁卡：走到教室右侧门洞会自动开门"));
        else
            m_footer->setText(QStringLiteral("Tab 关闭 · 悬停道具看用途"));
    }

    // 清空旧条目
    QLayoutItem *child;
    while ((child = m_listBox->layout()->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }

    if (items.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("空空的，去房间里找找发光的道具吧"), m_listBox);
        empty->setWordWrap(true);
        empty->setStyleSheet("font-size: 13px; color: #A9B7CC;");
        m_listBox->layout()->addWidget(empty);
    } else {
        // 每条道具一行：图标 + 名称 + 右侧问号，悬停显示用途/用法
        for (const QString &itemId : items) {
            auto *row = new QWidget(m_listBox);
            row->setObjectName("invRow");
            row->setAttribute(Qt::WA_StyledBackground, true);

            auto *h = new QHBoxLayout(row);
            h->setContentsMargins(6, 4, 6, 4);
            h->setSpacing(8);

            auto *icon = new QLabel(row);
            icon->setPixmap(ItemArt::icon(itemId, ROW_ICON));
            icon->setFixedSize(ROW_ICON, ROW_ICON);

            auto *name = new QLabel(itemName(itemId), row);
            name->setStyleSheet("font-size: 13px; color: #E8EEFA;");

            auto *mark = new QLabel(QStringLiteral("?"), row);
            mark->setStyleSheet("font-size: 12px; color: #91A9C8;");

            h->addWidget(icon);
            h->addWidget(name);
            h->addStretch();
            h->addWidget(mark);

            row->setProperty("invTip", itemTip(itemId));
            row->installEventFilter(this);

            m_listBox->layout()->addWidget(row);
        }
    }

    // 条目变了，弹窗高度要跟着重算
    if (m_open)
        updatePopupGeometry();
}

void InventoryPanel::toggleList()
{
    m_open = !m_open;

    if (m_open) {
        // 打开前先按当前内容定一次尺寸，避免沿用旧的 140 高度
        m_popup->adjustSize();
        updatePopupGeometry();
        m_popup->show();
        m_popup->raise();
    } else {
        m_popup->hide();
        m_tip->hide();
    }
}

void InventoryPanel::updatePopupGeometry()
{
    // 弹出框贴着图标右下方，宽度固定 230，高度按内容自适应
    m_popup->setFixedWidth(230);
    m_popup->adjustSize();

    const int h = m_popup->sizeHint().height();

    m_popup->resize(230, h);
    m_popup->move(12 + ICON_SIZE + 10, 12);
}

bool InventoryPanel::eventFilter(QObject *watched, QEvent *event)
{
    // 背包图标点击：开合列表
    if (watched == m_icon && event->type() == QEvent::MouseButtonRelease) {
        toggleList();
        return true;
    }

    // 道具行悬停：显示/隐藏用途提示气泡
    if (watched->property("invTip").isValid()) {
        if (event->type() == QEvent::Enter) {
            const QString text = watched->property("invTip").toString();

            m_tip->setMaximumWidth(300);
            m_tip->setText(text);
            m_tip->adjustSize();

            // 气泡放在条目右侧，避免盖住列表
            QWidget *row = qobject_cast<QWidget *>(watched);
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

QString InventoryPanel::pickupTip(const QString &itemId)
{
    if (itemId == QStringLiteral("key_classroom"))
        return QStringLiteral("走到教室右侧的绿色门洞，门会自动打开");

    if (itemId == QStringLiteral("cookie"))
        return QStringLiteral("靠近走廊的猪按 F 投喂");

    if (itemId == QStringLiteral("lab_password_note"))
        return QStringLiteral("按 R 查看上面的 for 循环代码");

    if (itemId == QStringLiteral("hidden_record"))
        return QStringLiteral("按 R 阅读记录内容");

    return QString();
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