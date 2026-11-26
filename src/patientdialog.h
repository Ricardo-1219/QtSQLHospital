#pragma once

#include <QDialog>
#include <QDate>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QSpinBox;

struct PatientInput
{
    QString id;
    QString idCard;
    QString name;
    int sex = 0;
    QDate birthDate;
    double height = 0;
    double weight = 0;
    QString mobilePhone;
    int age = 0;
};

class PatientDialog final : public QDialog
{
    Q_OBJECT

public:
    explicit PatientDialog(QWidget *parent = nullptr);

    void setPatient(const PatientInput &patient, bool editing);
    PatientInput patient() const;

    static bool validate(const PatientInput &patient,
                         QString *errorMessage,
                         bool requireIdentity = true);

private slots:
    void calculateAge();
    void submit();

private:
    bool m_editing = false;
    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_birthDateEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
    QSpinBox *m_ageSpin = nullptr;
    QLabel *m_errorLabel = nullptr;
};

