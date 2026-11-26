#include "loginpage.h"

#include "databasemanager.h"

#include <QDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(40, 34, 40, 40);
    rootLayout->setAlignment(Qt::AlignCenter);

    auto *card = new QFrame(this);
    card->setObjectName(QStringLiteral("LoginCard"));
    card->setFixedWidth(520);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(54, 42, 54, 42);
    cardLayout->setSpacing(18);

    auto *welcome = new QLabel(QStringLiteral("欢迎使用诊疗信息管理系统"), card);
    welcome->setObjectName(QStringLiteral("WelcomeTitle"));
    welcome->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(welcome);

    auto *hint = new QLabel(QStringLiteral("请使用管理员账户登录，默认账户为 admin / 123456"), card);
    hint->setObjectName(QStringLiteral("MutedLabel"));
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(14);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_userNameEdit = new QLineEdit(card);
    m_userNameEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    m_userNameEdit->setClearButtonEnabled(true);
    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    form->addRow(QStringLiteral("用户名："), m_userNameEdit);
    form->addRow(QStringLiteral("密　码："), m_passwordEdit);
    cardLayout->addLayout(form);

    m_errorLabel = new QLabel(card);
    m_errorLabel->setObjectName(QStringLiteral("ErrorLabel"));
    m_errorLabel->setAlignment(Qt::AlignCenter);
    m_errorLabel->setWordWrap(true);
    cardLayout->addWidget(m_errorLabel);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->setSpacing(12);
    auto *registerButton = new QPushButton(QStringLiteral("注册账户"), card);
    m_loginButton = new QPushButton(QStringLiteral("登录系统"), card);
    m_loginButton->setObjectName(QStringLiteral("PrimaryButton"));
    registerButton->setMinimumWidth(130);
    m_loginButton->setMinimumWidth(130);
    buttonLayout->addStretch();
    buttonLayout->addWidget(registerButton);
    buttonLayout->addWidget(m_loginButton);
    buttonLayout->addStretch();
    cardLayout->addLayout(buttonLayout);

    rootLayout->addWidget(card);

    connect(m_loginButton, &QPushButton::clicked, this, &LoginPage::submit);
    connect(registerButton, &QPushButton::clicked, this, &LoginPage::registerAccount);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginPage::submit);
    connect(m_userNameEdit, &QLineEdit::returnPressed,
            this, [this]() { m_passwordEdit->setFocus(); });

    m_userNameEdit->setText(QStringLiteral("admin"));
}

void LoginPage::clearForm()
{
    m_passwordEdit->clear();
    m_errorLabel->clear();
    m_userNameEdit->setFocus();
}

bool LoginPage::attemptLogin(const QString &userName, const QString &password)
{
    m_errorLabel->clear();
    if (userName.trimmed().isEmpty() || password.isEmpty()) {
        m_errorLabel->setText(QStringLiteral("用户名和密码不能为空。"));
        return false;
    }

    QString userId;
    QString fullName;
    QString errorMessage;
    if (!DatabaseManager::instance().authenticate(
            userName, password, &userId, &fullName, &errorMessage)) {
        m_errorLabel->setText(errorMessage);
        return false;
    }

    DatabaseManager::instance().logEvent(
        userId, QStringLiteral("用户登录：%1").arg(fullName));
    emit loginSucceeded(userId, fullName);
    return true;
}

void LoginPage::submit()
{
    attemptLogin(m_userNameEdit->text(), m_passwordEdit->text());
}

void LoginPage::registerAccount()
{
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("注册账户"));
    dialog.setMinimumWidth(430);

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(28, 26, 28, 24);
    layout->setSpacing(14);

    auto *tip = new QLabel(QStringLiteral("注册后可直接返回登录页面使用新账户。"), &dialog);
    tip->setObjectName(QStringLiteral("MutedLabel"));
    layout->addWidget(tip);

    auto *form = new QFormLayout;
    auto *fullNameEdit = new QLineEdit(&dialog);
    auto *userNameEdit = new QLineEdit(&dialog);
    auto *passwordEdit = new QLineEdit(&dialog);
    auto *confirmEdit = new QLineEdit(&dialog);
    passwordEdit->setEchoMode(QLineEdit::Password);
    confirmEdit->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("姓名："), fullNameEdit);
    form->addRow(QStringLiteral("用户名："), userNameEdit);
    form->addRow(QStringLiteral("密码："), passwordEdit);
    form->addRow(QStringLiteral("确认密码："), confirmEdit);
    layout->addLayout(form);

    auto *error = new QLabel(&dialog);
    error->setObjectName(QStringLiteral("ErrorLabel"));
    error->setWordWrap(true);
    layout->addWidget(error);

    auto *buttons = new QHBoxLayout;
    auto *cancel = new QPushButton(QStringLiteral("取消"), &dialog);
    auto *confirm = new QPushButton(QStringLiteral("完成注册"), &dialog);
    confirm->setObjectName(QStringLiteral("PrimaryButton"));
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(confirm);
    layout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(confirm, &QPushButton::clicked, &dialog, [&]() {
        if (passwordEdit->text() != confirmEdit->text()) {
            error->setText(QStringLiteral("两次输入的密码不一致。"));
            return;
        }
        QString message;
        if (!DatabaseManager::instance().createUser(
                fullNameEdit->text(), userNameEdit->text(), passwordEdit->text(), &message)) {
            error->setText(message);
            return;
        }
        m_userNameEdit->setText(userNameEdit->text().trimmed());
        m_passwordEdit->clear();
        dialog.accept();
    });

    if (dialog.exec() == QDialog::Accepted) {
        m_errorLabel->setStyleSheet(QStringLiteral("color: #15803d;"));
        m_errorLabel->setText(QStringLiteral("账户创建成功，请输入密码登录。"));
        m_passwordEdit->setFocus();
        QTimer::singleShot(2400, this, [this]() {
            m_errorLabel->clear();
            m_errorLabel->setStyleSheet(QString());
        });
    }
}
