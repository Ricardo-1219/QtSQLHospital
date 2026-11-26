#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>

class DatabaseManager final : public QObject
{
    Q_OBJECT

public:
    static DatabaseManager &instance();

    bool open(QString *errorMessage = nullptr);
    bool isOpen() const;
    QSqlDatabase database() const;
    QString databasePath() const;

    bool authenticate(const QString &userName,
                      const QString &password,
                      QString *userId = nullptr,
                      QString *fullName = nullptr,
                      QString *errorMessage = nullptr) const;
    bool createUser(const QString &fullName,
                    const QString &userName,
                    const QString &password,
                    QString *errorMessage = nullptr);
    bool logEvent(const QString &userId, const QString &event) const;

    static QString passwordHash(const QString &password);
    static QString newId();
    static QString nowText();

    bool runSelfTest(QString *report = nullptr);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool initializeSchema(QString *errorMessage);
    bool seedData(QString *errorMessage);
    bool executeStatements(const QString &sql, QString *errorMessage);

    QString m_connectionName;
    QString m_databasePath;
    bool m_open = false;
};

