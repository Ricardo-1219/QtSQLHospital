#include "homepage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

HomePage::HomePage(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(56, 46, 56, 34);
    rootLayout->setSpacing(24);

    auto *heading = new QLabel(QStringLiteral("诊疗业务管理"), this);
    heading->setObjectName(QStringLiteral("WelcomeTitle"));
    rootLayout->addWidget(heading);

    m_sessionLabel = new QLabel(this);
    m_sessionLabel->setObjectName(QStringLiteral("MutedLabel"));
    rootLayout->addWidget(m_sessionLabel);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(24);

    auto makeCard = [this, cards](const QString &title,
                                  const QString &description,
                                  Destination destination) {
        auto *card = new QToolButton(this);
        card->setObjectName(QStringLiteral("MenuCard"));
        card->setText(QStringLiteral("%1\n\n%2").arg(title, description));
        card->setToolButtonStyle(Qt::ToolButtonTextOnly);
        card->setCursor(Qt::PointingHandCursor);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        cards->addWidget(card);
        connect(card, &QToolButton::clicked, this,
                [this, destination]() { emit destinationRequested(destination); });
    };

    makeCard(QStringLiteral("患者管理"),
             QStringLiteral("查询、增加、修改与删除患者记录"),
             Destination::Patient);
    makeCard(QStringLiteral("医生管理"),
             QStringLiteral("查看医生与所属科室信息"),
             Destination::Doctor);
    makeCard(QStringLiteral("科室管理"),
             QStringLiteral("查看医院科室基础数据"),
             Destination::Department);

    rootLayout->addLayout(cards);
    rootLayout->addStretch();

    auto *infoCard = new QFrame(this);
    infoCard->setObjectName(QStringLiteral("ContentCard"));
    auto *infoLayout = new QHBoxLayout(infoCard);
    infoLayout->setContentsMargins(22, 16, 22, 16);
    auto *infoTitle = new QLabel(QStringLiteral("数据库与 View/Model 实验"), infoCard);
    infoTitle->setStyleSheet(QStringLiteral("font-weight: 600;"));
    auto *student = new QLabel(
        QStringLiteral("开发者：陈宇衡　学号：2024414290203　班级：软件工程2班"), infoCard);
    student->setObjectName(QStringLiteral("StudentLabel"));
    infoLayout->addWidget(infoTitle);
    infoLayout->addStretch();
    infoLayout->addWidget(student);
    rootLayout->addWidget(infoCard);
}

void HomePage::setSession(const QString &fullName, const QString &userId)
{
    m_sessionLabel->setText(
        QStringLiteral("当前登录：%1　用户编号：%2").arg(fullName, userId));
}
