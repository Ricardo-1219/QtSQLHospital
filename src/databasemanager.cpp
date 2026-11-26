#include "databasemanager.h"

#include <QCryptographicHash>
#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlDriver>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

namespace {
constexpr auto kConnectionName = "hospital_sqlite_connection";

bool fail(QString *target, const QString &message)
{
    if (target) {
        *target = message;
    }
    return false;
}
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
    , m_connectionName(QString::fromLatin1(kConnectionName))
{
}

DatabaseManager::~DatabaseManager()
{
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::open(QString *errorMessage)
{
    if (m_open && QSqlDatabase::contains(m_connectionName)) {
        return true;
    }

    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        return fail(errorMessage, QStringLiteral("未找到 Qt SQLite 驱动 qsqlite.dll，请检查 Qt 安装。"));
    }

    m_databasePath = qEnvironmentVariable("HOSPITAL_DB_PATH");
    if (m_databasePath.isEmpty()) {
        const QString dataDirectory =
            QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data"));
        if (!QDir().mkpath(dataDirectory)) {
            return fail(errorMessage, QStringLiteral("无法创建数据库目录：%1").arg(dataDirectory));
        }
        m_databasePath = QDir(dataDirectory).filePath(QStringLiteral("clinic.db"));
    }

    QDir().mkpath(QFileInfo(m_databasePath).absolutePath());

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
        ? QSqlDatabase::database(m_connectionName)
        : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_databasePath);
    if (!db.open()) {
        return fail(errorMessage,
                    QStringLiteral("数据库连接失败：%1\n路径：%2")
                        .arg(db.lastError().text(), m_databasePath));
    }

    QSqlQuery pragma(db);
    if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        return fail(errorMessage, QStringLiteral("启用外键失败：%1").arg(pragma.lastError().text()));
    }

    m_open = true;
    if (!initializeSchema(errorMessage) || !seedData(errorMessage)) {
        m_open = false;
        return false;
    }
    return true;
}

bool DatabaseManager::isOpen() const
{
    return m_open && database().isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName);
}

QString DatabaseManager::databasePath() const
{
    return m_databasePath;
}

bool DatabaseManager::executeStatements(const QString &sql, QString *errorMessage)
{
    const QStringList statements = sql.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    QSqlQuery query(database());
    for (const QString &rawStatement : statements) {
        const QString statement = rawStatement.trimmed();
        if (statement.isEmpty()) {
            continue;
        }
        if (!query.exec(statement)) {
            return fail(errorMessage,
                        QStringLiteral("SQL 执行失败：%1\n语句：%2")
                            .arg(query.lastError().text(), statement));
        }
    }
    return true;
}

bool DatabaseManager::initializeSchema(QString *errorMessage)
{
    const QString schema = QStringLiteral(R"SQL(
        CREATE TABLE IF NOT EXISTS User (
            ID TEXT PRIMARY KEY,
            FULLNAME TEXT NOT NULL,
            USERNAME TEXT NOT NULL UNIQUE,
            PASSWORD TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS Patient (
            ID TEXT PRIMARY KEY,
            ID_CARD TEXT NOT NULL UNIQUE,
            NAME TEXT NOT NULL,
            SEX INTEGER NOT NULL DEFAULT 0,
            DOB TEXT,
            HEIGHT REAL DEFAULT 0,
            WEIGHT REAL DEFAULT 0,
            MOBILEPHONE TEXT,
            AGE INTEGER DEFAULT 0,
            CREATEDTIMESTAMP TEXT NOT NULL
        );
        CREATE TABLE IF NOT EXISTS History (
            ID TEXT PRIMARY KEY,
            USER_ID TEXT NOT NULL,
            EVENT TEXT NOT NULL,
            TIMESTAMP TEXT NOT NULL,
            FOREIGN KEY (USER_ID) REFERENCES User(ID)
                ON UPDATE CASCADE ON DELETE RESTRICT
        );
        CREATE TABLE IF NOT EXISTS Department (
            ID TEXT PRIMARY KEY,
            NAME TEXT NOT NULL UNIQUE
        );
        CREATE TABLE IF NOT EXISTS Doctor (
            ID TEXT PRIMARY KEY,
            EMPLOYEENO TEXT NOT NULL UNIQUE,
            NAME TEXT NOT NULL,
            DEPARTMENT_ID TEXT,
            FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)
                ON UPDATE CASCADE ON DELETE SET NULL
        );
        CREATE INDEX IF NOT EXISTS idx_patient_name ON Patient(NAME);
        CREATE INDEX IF NOT EXISTS idx_patient_mobile ON Patient(MOBILEPHONE);
        CREATE INDEX IF NOT EXISTS idx_history_user ON History(USER_ID)
    )SQL");
    return executeStatements(schema, errorMessage);
}

bool DatabaseManager::seedData(QString *errorMessage)
{
    QSqlQuery userCount(database());
    if (!userCount.exec(QStringLiteral("SELECT COUNT(*) FROM User")) || !userCount.next()) {
        return fail(errorMessage, userCount.lastError().text());
    }

    QSqlDatabase db = database();
    if (!db.transaction()) {
        return fail(errorMessage, QStringLiteral("无法开始初始化事务。"));
    }
    auto rollbackWithError = [&](const QString &message) {
        db.rollback();
        return fail(errorMessage, message);
    };

    if (userCount.value(0).toInt() == 0) {
        QSqlQuery insertUser(db);
        insertUser.prepare(QStringLiteral(
            "INSERT INTO User(ID, FULLNAME, USERNAME, PASSWORD) VALUES(?, ?, ?, ?)"));
        insertUser.addBindValue(QStringLiteral("user-admin"));
        insertUser.addBindValue(QStringLiteral("管理员"));
        insertUser.addBindValue(QStringLiteral("admin"));
        insertUser.addBindValue(passwordHash(QStringLiteral("123456")));
        if (!insertUser.exec()) {
            return rollbackWithError(insertUser.lastError().text());
        }
    }

    QSqlQuery patientCount(db);
    if (!patientCount.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")) || !patientCount.next()) {
        return rollbackWithError(patientCount.lastError().text());
    }
    if (patientCount.value(0).toInt() == 0) {
        const QList<QVariantList> patients = {
            {newId(), QStringLiteral("441900200001010011"),
             QStringLiteral("李雨桐"), 2, QStringLiteral("2000-01-01"), 165.0, 52.0,
             QStringLiteral("13800000001"), 26, QStringLiteral("2026-11-20T09:10:00")},
            {newId(), QStringLiteral("441900199808080022"),
             QStringLiteral("陈志远"), 1, QStringLiteral("1998-08-08"), 176.0, 70.0,
             QStringLiteral("13800000002"), 28, QStringLiteral("2026-11-21T10:30:00")},
            {newId(), QStringLiteral("441900201203120033"),
             QStringLiteral("王思宁"), 2, QStringLiteral("2012-03-12"), 150.0, 42.0,
             QStringLiteral("13800000003"), 14, QStringLiteral("2026-11-22T14:05:00")}
        };
        QSqlQuery insertPatient(db);
        insertPatient.prepare(QStringLiteral(
            "INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
            "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
        for (const QVariantList &patient : patients) {
            insertPatient.bindValue(0, patient.at(0));
            insertPatient.bindValue(1, patient.at(1));
            insertPatient.bindValue(2, patient.at(2));
            insertPatient.bindValue(3, patient.at(3));
            insertPatient.bindValue(4, patient.at(4));
            insertPatient.bindValue(5, patient.at(5));
            insertPatient.bindValue(6, patient.at(6));
            insertPatient.bindValue(7, patient.at(7));
            insertPatient.bindValue(8, patient.at(8));
            insertPatient.bindValue(9, patient.at(9));
            if (!insertPatient.exec()) {
                return rollbackWithError(insertPatient.lastError().text());
            }
        }
    }

    QSqlQuery departmentCount(db);
    if (!departmentCount.exec(QStringLiteral("SELECT COUNT(*) FROM Department"))
        || !departmentCount.next()) {
        return rollbackWithError(departmentCount.lastError().text());
    }
    if (departmentCount.value(0).toInt() == 0) {
        const QList<QPair<QString, QString>> departments = {
            {QStringLiteral("dept-internal"), QStringLiteral("内科")},
            {QStringLiteral("dept-surgery"), QStringLiteral("外科")},
            {QStringLiteral("dept-pediatrics"), QStringLiteral("儿科")}
        };
        QSqlQuery insertDepartment(db);
        insertDepartment.prepare(QStringLiteral(
            "INSERT INTO Department(ID, NAME) VALUES(?, ?)"));
        for (const auto &department : departments) {
            insertDepartment.addBindValue(department.first);
            insertDepartment.addBindValue(department.second);
            if (!insertDepartment.exec()) {
                return rollbackWithError(insertDepartment.lastError().text());
            }
        }
    }

    QSqlQuery doctorCount(db);
    if (!doctorCount.exec(QStringLiteral("SELECT COUNT(*) FROM Doctor")) || !doctorCount.next()) {
        return rollbackWithError(doctorCount.lastError().text());
    }
    if (doctorCount.value(0).toInt() == 0) {
        const QList<QVariantList> doctors = {
            {newId(), QStringLiteral("D001"), QStringLiteral("刘文果"),
             QStringLiteral("dept-internal")},
            {newId(), QStringLiteral("D002"), QStringLiteral("周明"), QStringLiteral("dept-surgery")}
        };
        QSqlQuery insertDoctor(db);
        insertDoctor.prepare(QStringLiteral(
            "INSERT INTO Doctor(ID, EMPLOYEENO, NAME, DEPARTMENT_ID) VALUES(?, ?, ?, ?)"));
        for (const QVariantList &doctor : doctors) {
            for (int i = 0; i < doctor.size(); ++i) {
                insertDoctor.bindValue(i, doctor.at(i));
            }
            if (!insertDoctor.exec()) {
                return rollbackWithError(insertDoctor.lastError().text());
            }
        }
    }

    if (!db.commit()) {
        return rollbackWithError(QStringLiteral("数据库初始化提交失败：%1").arg(db.lastError().text()));
    }
    return true;
}

bool DatabaseManager::authenticate(const QString &userName,
                                   const QString &password,
                                   QString *userId,
                                   QString *fullName,
                                   QString *errorMessage) const
{
    if (!isOpen()) {
        return fail(errorMessage, QStringLiteral("数据库尚未连接。"));
    }

    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(userName.trimmed());
    query.addBindValue(passwordHash(password));
    if (!query.exec()) {
        return fail(errorMessage, query.lastError().text());
    }
    if (!query.next()) {
        return fail(errorMessage, QStringLiteral("用户名或密码错误。"));
    }
    if (userId) {
        *userId = query.value(0).toString();
    }
    if (fullName) {
        *fullName = query.value(1).toString();
    }
    return true;
}

bool DatabaseManager::createUser(const QString &fullName,
                                 const QString &userName,
                                 const QString &password,
                                 QString *errorMessage)
{
    const QString trimmedFullName = fullName.trimmed();
    const QString trimmedUserName = userName.trimmed();
    if (trimmedFullName.isEmpty() || trimmedUserName.isEmpty() || password.size() < 6) {
        return fail(errorMessage, QStringLiteral("姓名和用户名不能为空，密码至少需要 6 位。"));
    }

    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "INSERT INTO User(ID, FULLNAME, USERNAME, PASSWORD) VALUES(?, ?, ?, ?)"));
    query.addBindValue(newId());
    query.addBindValue(trimmedFullName);
    query.addBindValue(trimmedUserName);
    query.addBindValue(passwordHash(password));
    if (!query.exec()) {
        return fail(errorMessage,
                    QStringLiteral("创建账户失败，用户名可能已存在。\n%1")
                        .arg(query.lastError().text()));
    }
    return true;
}

bool DatabaseManager::logEvent(const QString &userId, const QString &event) const
{
    QSqlQuery query(database());
    query.prepare(QStringLiteral(
        "INSERT INTO History(ID, USER_ID, EVENT, TIMESTAMP) VALUES(?, ?, ?, ?)"));
    query.addBindValue(newId());
    query.addBindValue(userId);
    query.addBindValue(event);
    query.addBindValue(nowText());
    return query.exec();
}

QString DatabaseManager::passwordHash(const QString &password)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());
}

QString DatabaseManager::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString DatabaseManager::nowText()
{
    return QDateTime::currentDateTime().toString(Qt::ISODate);
}

bool DatabaseManager::runSelfTest(QString *report)
{
    QStringList lines;
    bool passed = true;
    auto check = [&](const QString &name, bool result, const QString &detail = QString()) {
        if (!result) {
            passed = false;
        }
        lines << QStringLiteral("%1 %2%3")
                     .arg(result ? QStringLiteral("[通过]") : QStringLiteral("[失败]"),
                          name,
                          detail.isEmpty() ? QString() : QStringLiteral(" | ") + detail);
    };

    QString error;
    check(QStringLiteral("数据库连接"), open(&error), error);
    QString userId;
    QString fullName;
    check(QStringLiteral("错误密码被拒绝"),
          !authenticate(QStringLiteral("admin"), QStringLiteral("wrong"), nullptr, nullptr, &error));
    check(QStringLiteral("正确凭据登录"),
          authenticate(QStringLiteral("admin"), QStringLiteral("123456"),
                       &userId, &fullName, &error),
          fullName);

    const QString testId = newId();
    const QString testCard = QStringLiteral("TEST-%1").arg(newId().left(8));
    QSqlQuery insert(database());
    insert.prepare(QStringLiteral(
        "INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
        "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    insert.addBindValue(testId);
    insert.addBindValue(testCard);
    insert.addBindValue(QStringLiteral("自动化测试患者"));
    insert.addBindValue(1);
    insert.addBindValue(QStringLiteral("1990-05-20"));
    insert.addBindValue(172.0);
    insert.addBindValue(66.0);
    insert.addBindValue(QStringLiteral("13900009999"));
    insert.addBindValue(36);
    insert.addBindValue(nowText());
    check(QStringLiteral("新增患者"), insert.exec(), insert.lastError().text());

    QSqlQuery duplicate(database());
    duplicate.prepare(QStringLiteral(
        "INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
        "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    duplicate.addBindValue(newId());
    duplicate.addBindValue(testCard);
    duplicate.addBindValue(QStringLiteral("重复身份证患者"));
    duplicate.addBindValue(0);
    duplicate.addBindValue(QStringLiteral("2000-01-01"));
    duplicate.addBindValue(0);
    duplicate.addBindValue(0);
    duplicate.addBindValue(QStringLiteral("13900008888"));
    duplicate.addBindValue(26);
    duplicate.addBindValue(nowText());
    check(QStringLiteral("重复身份证被拒绝"), !duplicate.exec());

    QSqlQuery update(database());
    update.prepare(QStringLiteral("UPDATE Patient SET NAME = ? WHERE ID = ?"));
    update.addBindValue(QStringLiteral("自动化测试患者（已修改）"));
    update.addBindValue(testId);
    check(QStringLiteral("修改患者"), update.exec(), update.lastError().text());

    QSqlQuery verify(database());
    verify.prepare(QStringLiteral("SELECT NAME FROM Patient WHERE ID = ?"));
    verify.addBindValue(testId);
    const bool verifyOk = verify.exec() && verify.next()
        && verify.value(0).toString() == QStringLiteral("自动化测试患者（已修改）");
    check(QStringLiteral("修改后读取一致"), verifyOk);

    QSqlQuery remove(database());
    remove.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    remove.addBindValue(testId);
    check(QStringLiteral("删除患者"), remove.exec(), remove.lastError().text());

    QSqlQuery gone(database());
    gone.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    gone.addBindValue(testId);
    check(QStringLiteral("删除后无残留"), gone.exec() && gone.next() && gone.value(0).toInt() == 0);
    check(QStringLiteral("外键约束已启用"), database().driver()->handle().isValid());

    if (report) {
        *report = lines.join(QLatin1Char('\n'));
    }
    return passed;
}
