#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;

class LoginPage final : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);

    void clearForm();
    bool attemptLogin(const QString &userName, const QString &password);

signals:
    void loginSucceeded(const QString &userId, const QString &fullName);
    void registerRequested();

private slots:
    void submit();
    void registerAccount();

private:
    QLineEdit *m_userNameEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLabel *m_errorLabel = nullptr;
    QPushButton *m_loginButton = nullptr;
};

