#include "databasemanager.h"
#include "mainwindow.h"
#include "patientdialog.h"
#include "patientpage.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStyleFactory>
#include <QTextStream>
#include <QTimer>

#include <cstdio>

namespace {
void writeTextFile(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QTextStream stream(&file);
        stream.setEncoding(QStringConverter::Utf8);
        stream << text;
    }
}

int runSelfTest()
{
    QString report;
    const bool passed = DatabaseManager::instance().runSelfTest(&report);
    report += QStringLiteral("\n结果：%1\n").arg(
        passed ? QStringLiteral("全部通过") : QStringLiteral("存在失败项"));
    writeTextFile(
        QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("data/self_test_results.txt")),
        report);
    std::fprintf(stdout, "%s", report.toUtf8().constData());
    std::fflush(stdout);
    return passed ? 0 : 1;
}

int captureScreenshots(const QString &outputDirectory)
{
    QDir().mkpath(outputDirectory);
    MainWindow window;
    window.resize(1180, 760);
    window.show();

    QApplication::processEvents();
    const QString loginPath = QDir(outputDirectory).filePath(QStringLiteral("01_login.png"));
    const QString loginErrorPath =
        QDir(outputDirectory).filePath(QStringLiteral("01b_login_error.png"));
    const QString homePath = QDir(outputDirectory).filePath(QStringLiteral("02_home.png"));
    const QString patientPath = QDir(outputDirectory).filePath(QStringLiteral("03_patient.png"));
    const QString noResultPath =
        QDir(outputDirectory).filePath(QStringLiteral("03b_patient_no_result.png"));
    const QString addDialogPath =
        QDir(outputDirectory).filePath(QStringLiteral("04_patient_edit.png"));
    const QString doctorPath = QDir(outputDirectory).filePath(QStringLiteral("05_doctor.png"));

    if (!window.grab().save(loginPath)) {
        return 2;
    }
    window.showLoginErrorForDemo();
    QApplication::processEvents();
    if (!window.grab().save(loginErrorPath)) {
        return 21;
    }
    if (!window.performDemoLogin()) {
        return 3;
    }
    QApplication::processEvents();
    if (!window.grab().save(homePath)) {
        return 4;
    }
    window.openPatientForDemo();
    QApplication::processEvents();
    if (!window.grab().save(patientPath)) {
        return 5;
    }
    if (auto *patientPage = window.findChild<PatientPage *>()) {
        patientPage->searchForDemo(QStringLiteral("不存在的患者"));
        QApplication::processEvents();
        if (!window.grab().save(noResultPath)) {
            return 6;
        }
    }

    PatientDialog dialog(&window);
    dialog.show();
    QApplication::processEvents();
    if (!dialog.grab().save(addDialogPath)) {
        return 7;
    }
    dialog.close();

    window.openDoctorForDemo();
    QApplication::processEvents();
    if (!window.grab().save(doctorPath)) {
        return 8;
    }
    return 0;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("DongguanUniversityOfTechnology"));
    QCoreApplication::setApplicationName(QStringLiteral("QtSQLHospital"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }

    QString databaseError;
    if (!DatabaseManager::instance().open(&databaseError)) {
        writeTextFile(
            QDir(QCoreApplication::applicationDirPath())
                .filePath(QStringLiteral("data/database_error.txt")),
            databaseError);
        std::fprintf(stderr, "%s\n", databaseError.toUtf8().constData());
        return 10;
    }

    const QStringList arguments = app.arguments();
    if (arguments.contains(QStringLiteral("--self-test"))) {
        return runSelfTest();
    }

    const int screenshotIndex = arguments.indexOf(QStringLiteral("--screenshots"));
    if (screenshotIndex >= 0 && screenshotIndex + 1 < arguments.size()) {
        QTimer::singleShot(0, &app, [&app, outputDirectory = arguments.at(screenshotIndex + 1)]() {
            app.exit(captureScreenshots(outputDirectory));
        });
        return app.exec();
    }

    MainWindow window;
    window.show();
    return app.exec();
}
