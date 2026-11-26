#pragma once

#include <QDate>
#include <QWidget>

class QLabel;
class QLineEdit;
class QSortFilterProxyModel;
class QTableView;
class PatientModel;

class PatientPage final : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);

    void setUser(const QString &userId);
    void refresh();
    void searchForDemo(const QString &text);

private slots:
    void addPatient();
    void editPatient();
    void deletePatient();
    void applySearch(const QString &text);
    void updateStatus();

private:
    int selectedSourceRow() const;
    bool loadPatientRow(int sourceRow, QString *id, QString *idCard, QString *name,
                        int *sex, QDate *birthDate, double *height, double *weight,
                        QString *mobilePhone, int *age) const;

    QString m_userId;
    PatientModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxy = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
};

