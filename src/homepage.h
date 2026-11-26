#pragma once

#include <QWidget>

class QLabel;

class HomePage final : public QWidget
{
    Q_OBJECT

public:
    enum class Destination {
        Patient,
        Doctor,
        Department
    };
    Q_ENUM(Destination)

    explicit HomePage(QWidget *parent = nullptr);

    void setSession(const QString &fullName, const QString &userId);

signals:
    void destinationRequested(HomePage::Destination destination);

private:
    QLabel *m_sessionLabel = nullptr;
};

