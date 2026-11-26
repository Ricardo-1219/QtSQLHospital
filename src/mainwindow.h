#pragma once

#include "homepage.h"

#include <QMainWindow>

class QLabel;
class QStackedWidget;
class QToolButton;
class LoginPage;
class HomePage;
class PatientPage;
class EntityPage;

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    bool performDemoLogin();
    void showLoginErrorForDemo();
    void openPatientForDemo();
    void openDoctorForDemo();
    void openDepartmentForDemo();

private slots:
    void handleLogin(const QString &userId, const QString &fullName);
    void handleHomeDestination(HomePage::Destination destination);
    void goBack();
    void logout();

private:
    enum PageIndex {
        LoginIndex = 0,
        HomeIndex = 1,
        PatientIndex = 2,
        DoctorIndex = 3,
        DepartmentIndex = 4
    };

    void showPage(int index, const QString &title);
    void updateNavigation(int index);
    void centerOnScreen();

    QStackedWidget *m_stack = nullptr;
    QLabel *m_titleLabel = nullptr;
    QToolButton *m_backButton = nullptr;
    QToolButton *m_logoutButton = nullptr;
    LoginPage *m_loginPage = nullptr;
    HomePage *m_homePage = nullptr;
    PatientPage *m_patientPage = nullptr;
    EntityPage *m_doctorPage = nullptr;
    EntityPage *m_departmentPage = nullptr;
    QString m_userId;
};

