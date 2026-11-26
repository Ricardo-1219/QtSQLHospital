#include "mainwindow.h"

#include "entitypage.h"
#include "homepage.h"
#include "loginpage.h"
#include "patientpage.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScreen>
#include <QShortcut>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("医院诊疗信息管理系统"));
    setMinimumSize(980, 680);
    resize(1180, 760);

    auto *root = new QWidget(this);
    root->setObjectName(QStringLiteral("RootWidget"));
    setCentralWidget(root);

    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *topBar = new QFrame(root);
    topBar->setObjectName(QStringLiteral("TopBar"));
    topBar->setFixedHeight(70);
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(22, 10, 22, 10);
    topLayout->setSpacing(14);

    m_backButton = new QToolButton(topBar);
    m_backButton->setObjectName(QStringLiteral("BackButton"));
    m_backButton->setText(QStringLiteral("‹"));
    m_backButton->setToolTip(QStringLiteral("返回"));
    m_backButton->setCursor(Qt::PointingHandCursor);

    m_titleLabel = new QLabel(topBar);
    m_titleLabel->setObjectName(QStringLiteral("PageTitle"));
    m_titleLabel->setAlignment(Qt::AlignCenter);

    m_logoutButton = new QToolButton(topBar);
    m_logoutButton->setObjectName(QStringLiteral("LogoutButton"));
    m_logoutButton->setText(QStringLiteral("↪"));
    m_logoutButton->setToolTip(QStringLiteral("退出登录"));
    m_logoutButton->setCursor(Qt::PointingHandCursor);

    topLayout->addWidget(m_backButton);
    topLayout->addWidget(m_titleLabel, 1);
    topLayout->addWidget(m_logoutButton);
    rootLayout->addWidget(topBar);

    m_stack = new QStackedWidget(root);
    rootLayout->addWidget(m_stack, 1);

    m_loginPage = new LoginPage(m_stack);
    m_homePage = new HomePage(m_stack);
    m_patientPage = new PatientPage(m_stack);
    m_doctorPage = new EntityPage(
        QStringLiteral("医生与科室通过 DEPARTMENT_ID 外键关联。"),
        QStringLiteral(
            "SELECT d.EMPLOYEENO AS employee_no, d.NAME AS doctor_name, "
            "p.NAME AS department_name FROM Doctor d "
            "LEFT JOIN Department p ON p.ID = d.DEPARTMENT_ID ORDER BY d.EMPLOYEENO"),
        {QStringLiteral("工号"), QStringLiteral("医生姓名"), QStringLiteral("所属科室")},
        m_stack);
    m_departmentPage = new EntityPage(
        QStringLiteral("科室数据作为 Doctor 表的外键引用目标。"),
        QStringLiteral("SELECT ID AS department_id, NAME AS department_name "
                       "FROM Department ORDER BY NAME"),
        {QStringLiteral("科室编号"), QStringLiteral("科室名称")},
        m_stack);

    m_stack->addWidget(m_loginPage);
    m_stack->addWidget(m_homePage);
    m_stack->addWidget(m_patientPage);
    m_stack->addWidget(m_doctorPage);
    m_stack->addWidget(m_departmentPage);

    connect(m_loginPage, &LoginPage::loginSucceeded,
            this, &MainWindow::handleLogin);
    connect(m_homePage, &HomePage::destinationRequested,
            this, &MainWindow::handleHomeDestination);
    connect(m_backButton, &QToolButton::clicked, this, &MainWindow::goBack);
    connect(m_logoutButton, &QToolButton::clicked, this, &MainWindow::logout);

    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        if (m_stack->currentIndex() == LoginIndex) {
            return;
        }
        goBack();
    });

    showPage(LoginIndex, QStringLiteral("登录"));
    centerOnScreen();
}

void MainWindow::centerOnScreen()
{
    const QScreen *screen = QApplication::primaryScreen();
    if (!screen) {
        return;
    }
    const QRect available = screen->availableGeometry();
    move(available.center() - rect().center());
}

void MainWindow::showPage(int index, const QString &title)
{
    m_stack->setCurrentIndex(index);
    m_titleLabel->setText(title);
    updateNavigation(index);
}

void MainWindow::updateNavigation(int index)
{
    const bool login = index == LoginIndex;
    const bool home = index == HomeIndex;
    m_backButton->setVisible(!login && !home);
    m_logoutButton->setVisible(!login);
    m_logoutButton->setToolTip(QStringLiteral("退出当前账户"));
}

void MainWindow::handleLogin(const QString &userId, const QString &fullName)
{
    m_userId = userId;
    m_homePage->setSession(fullName, userId);
    m_patientPage->setUser(userId);
    showPage(HomeIndex, QStringLiteral("欢迎"));
}

void MainWindow::handleHomeDestination(HomePage::Destination destination)
{
    switch (destination) {
    case HomePage::Destination::Patient:
        m_patientPage->refresh();
        showPage(PatientIndex, QStringLiteral("患者管理"));
        break;
    case HomePage::Destination::Doctor:
        m_doctorPage->refresh();
        showPage(DoctorIndex, QStringLiteral("医生管理"));
        break;
    case HomePage::Destination::Department:
        m_departmentPage->refresh();
        showPage(DepartmentIndex, QStringLiteral("科室管理"));
        break;
    }
}

void MainWindow::goBack()
{
    if (m_stack->currentIndex() == HomeIndex) {
        return;
    }
    if (m_stack->currentIndex() == LoginIndex) {
        return;
    }
    showPage(HomeIndex, QStringLiteral("欢迎"));
}

void MainWindow::logout()
{
    m_userId.clear();
    m_loginPage->clearForm();
    showPage(LoginIndex, QStringLiteral("登录"));
}

bool MainWindow::performDemoLogin()
{
    return m_loginPage->attemptLogin(QStringLiteral("admin"), QStringLiteral("123456"));
}

void MainWindow::showLoginErrorForDemo()
{
    m_loginPage->attemptLogin(QStringLiteral("admin"), QStringLiteral("error-password"));
}

void MainWindow::openPatientForDemo()
{
    m_patientPage->refresh();
    showPage(PatientIndex, QStringLiteral("患者管理"));
}

void MainWindow::openDoctorForDemo()
{
    m_doctorPage->refresh();
    showPage(DoctorIndex, QStringLiteral("医生管理"));
}

void MainWindow::openDepartmentForDemo()
{
    m_departmentPage->refresh();
    showPage(DepartmentIndex, QStringLiteral("科室管理"));
}
