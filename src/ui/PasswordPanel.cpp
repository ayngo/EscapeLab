#include "ui/PasswordPanel.h"
#include "core/AudioManager.h"

#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace {
const int kHintCount = 3;

QString hintText(int level)
{
    switch (level) {
    case 1:
        return QStringLiteral("密码不在终端上。想一想，哪里见过和验收程序有关的文字？");
    case 2:
        return QStringLiteral("纸条上的代码不是摆设：注意循环从哪里开始、在什么条件下结束。");
    case 3:
        return QStringLiteral("别急着算循环体，答案藏在让循环停下来的那个边界里。");
    default:
        return QString();
    }
}
}

PasswordPanel::PasswordPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("PasswordPanel");
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(320);

    setStyleSheet(
        "#PasswordPanel {"
        "  background-color: rgba(15, 24, 42, 245);"
        "  border: 2px solid #F5D58A;"
        "  border-radius: 12px;"
        "}"
        "QLabel { color: #E8D9A8; font-size: 14px; }"
        "QLineEdit {"
        "  background-color: rgba(255,255,255,20);"
        "  color: #fff; border: 1px solid #F5D58A; border-radius: 6px;"
        "  padding: 6px; font-size: 15px;"
        "}"
        "QPushButton {"
        "  background-color: #F5D58A; color: #2a2010; border: none;"
        "  border-radius: 6px; padding: 7px 16px; font-weight: bold;"
        "}"
        "QPushButton#cancelBtn { background-color: rgba(255,255,255,40); color: #eee; }"
        "QPushButton#hintBtn {"
        "  background-color: rgba(96, 210, 190, 35); color: #9FE8DC;"
        "  border: 1px solid rgba(96, 210, 190, 140); font-weight: normal;"
        "  padding: 5px 10px; font-size: 12px;"
        "}"
        "QPushButton#hintBtn:hover { background-color: rgba(96, 210, 190, 70); }"
        "QPushButton#hintBtn:disabled {"
        "  color: #6C7C8C; border-color: rgba(145, 169, 200, 80); background: transparent;"
        "}"
        );

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 18);
    root->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("系统修复 — 输入管理员密码"), this);
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);

    // 常驻一句谜面式线索：有方向但不报答案
    m_clue = new QLabel(
        QStringLiteral("线索：密码不是随机数，它藏在验收程序的逻辑里。"), this);
    m_clue->setAlignment(Qt::AlignCenter);
    m_clue->setWordWrap(true);
    m_clue->setStyleSheet("color: #91A9C8; font-size: 12px;");
    root->addWidget(m_clue);

    m_edit = new QLineEdit(this);
    m_edit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_edit->setEchoMode(QLineEdit::Password);
    root->addWidget(m_edit);

    m_hint = new QLabel(QStringLiteral(""), this);
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setWordWrap(true);
    m_hint->setStyleSheet("color: #FF9A9A;");
    root->addWidget(m_hint);

    auto *row = new QHBoxLayout();
    m_hintBtn = new QPushButton(QStringLiteral("给点提示"), this);
    m_hintBtn->setObjectName("hintBtn");
    m_hintBtn->setCursor(Qt::PointingHandCursor);
    m_hintBtn->setToolTip(QStringLiteral("一步一步放出方向，不直接给答案"));
    m_ok = new QPushButton(QStringLiteral("确认修复"), this);
    m_cancel = new QPushButton(QStringLiteral("取消"), this);
    m_cancel->setObjectName("cancelBtn");
    row->addWidget(m_hintBtn);
    row->addStretch();
    row->addWidget(m_ok);
    row->addWidget(m_cancel);
    root->addLayout(row);

    connect(m_ok, &QPushButton::clicked, this, &PasswordPanel::onSubmit);
    connect(m_cancel, &QPushButton::clicked, this, &PasswordPanel::closed);
    connect(m_hintBtn, &QPushButton::clicked, this, &PasswordPanel::revealNextHint);
    connect(m_edit, &QLineEdit::returnPressed, this, &PasswordPanel::onSubmit);
}

void PasswordPanel::openPanel()
{
    m_edit->clear();
    m_hint->clear();
    m_wrongCount = 0;
    m_hintLevel = 0;
    m_hintBtn->setEnabled(true);
    m_hintBtn->setText(QStringLiteral("给点提示"));
    show();
    raise();
    m_edit->setFocus();
}

// 「给点提示」：每点一次多放一级，最多三级
void PasswordPanel::revealNextHint()
{
    applyHintLevel(qMin(m_hintLevel + 1, kHintCount));
}

void PasswordPanel::applyHintLevel(int level)
{
    m_hintLevel = qMax(m_hintLevel, qBound(0, level, kHintCount));

    if (m_hintLevel <= 0)
        return;

    m_hint->setStyleSheet("color: #F5D58A; font-size: 12px;");
    m_hint->setText(QStringLiteral("提示 %1 / %2：%3")
                        .arg(m_hintLevel)
                        .arg(kHintCount)
                        .arg(hintText(m_hintLevel)));

    if (m_hintLevel >= kHintCount) {
        m_hintBtn->setEnabled(false);
        m_hintBtn->setText(QStringLiteral("提示已给完"));
    }
}

void PasswordPanel::onSubmit()
{
    // 管理员密码（成员 C 暂定，后续可与成员 B 对话线索对齐）
    const QString kAdminPassword = QStringLiteral("2024");

    if (m_edit->text().trimmed() == kAdminPassword) {
        emit repaired();
    } else {
        AudioManager::instance()->playEffect(QStringLiteral("error"));
        ++m_wrongCount;

        // 输错 2 / 4 / 6 次自动放宽一级提示，避免在这里彻底卡死
        const int autoLevel = m_wrongCount >= 6
                                  ? 3
                                  : m_wrongCount >= 4
                                        ? 2
                                        : m_wrongCount >= 2 ? 1 : 0;

        if (autoLevel > m_hintLevel) {
            applyHintLevel(autoLevel);
        } else {
            m_hint->setStyleSheet("color: #FF9A9A; font-size: 12px;");
            m_hint->setText(QStringLiteral("密码不对。再看一眼纸条上的循环条件。"));
        }

        m_edit->clear();
        m_edit->setFocus();
    }
}
