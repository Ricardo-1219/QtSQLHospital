#include "patientdialog.h"

#include "databasemanager.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QVBoxLayout>

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("编辑患者信息"));
    setModal(true);
    setMinimumWidth(520);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(30, 28, 30, 24);
    rootLayout->setSpacing(16);

    auto *title = new QLabel(QStringLiteral("维护患者基本资料"), this);
    title->setObjectName(QStringLiteral("WelcomeTitle"));
    title->setStyleSheet(QStringLiteral("font-size: 23px;"));
    rootLayout->addWidget(title);

    auto *hint = new QLabel(QStringLiteral("姓名、身份证号、出生日期和手机号为必填项。"), this);
    hint->setObjectName(QStringLiteral("MutedLabel"));
    rootLayout->addWidget(hint);

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(12);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setReadOnly(true);
    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setPlaceholderText(QStringLiteral("例如 441900200001010011"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入患者姓名"));

    m_sexCombo = new QComboBox(this);
    m_sexCombo->addItem(QStringLiteral("未填写"), 0);
    m_sexCombo->addItem(QStringLiteral("男"), 1);
    m_sexCombo->addItem(QStringLiteral("女"), 2);

    m_birthDateEdit = new QDateEdit(this);
    m_birthDateEdit->setCalendarPopup(true);
    m_birthDateEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_birthDateEdit->setMaximumDate(QDate::currentDate());

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setRange(0, 250);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setRange(0, 400);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setPlaceholderText(QStringLiteral("11 位手机号"));
    m_mobileEdit->setMaxLength(11);

    m_ageSpin = new QSpinBox(this);
    m_ageSpin->setRange(0, 150);
    m_ageSpin->setSuffix(QStringLiteral(" 岁"));

    form->addRow(QStringLiteral("记录 ID："), m_idEdit);
    form->addRow(QStringLiteral("身份证号："), m_idCardEdit);
    form->addRow(QStringLiteral("姓名："), m_nameEdit);
    form->addRow(QStringLiteral("性别："), m_sexCombo);
    form->addRow(QStringLiteral("出生日期："), m_birthDateEdit);
    form->addRow(QStringLiteral("身高："), m_heightSpin);
    form->addRow(QStringLiteral("体重："), m_weightSpin);
    form->addRow(QStringLiteral("手机号："), m_mobileEdit);
    form->addRow(QStringLiteral("年龄："), m_ageSpin);
    rootLayout->addLayout(form);

    m_errorLabel = new QLabel(this);
    m_errorLabel->setObjectName(QStringLiteral("ErrorLabel"));
    m_errorLabel->setWordWrap(true);
    rootLayout->addWidget(m_errorLabel);

    auto *buttons = new QHBoxLayout;
    auto *cancel = new QPushButton(QStringLiteral("取消"), this);
    auto *save = new QPushButton(QStringLiteral("保存"), this);
    save->setObjectName(QStringLiteral("PrimaryButton"));
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    rootLayout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &PatientDialog::submit);
    connect(m_birthDateEdit, &QDateEdit::dateChanged,
            this, &PatientDialog::calculateAge);

    PatientInput defaults;
    defaults.id = DatabaseManager::newId();
    defaults.birthDate = QDate(2000, 1, 1);
    setPatient(defaults, false);
    calculateAge();
}

void PatientDialog::setPatient(const PatientInput &patient, bool editing)
{
    m_editing = editing;
    setWindowTitle(editing ? QStringLiteral("编辑患者信息") : QStringLiteral("添加患者信息"));
    m_idEdit->setText(patient.id);
    m_idCardEdit->setText(patient.idCard);
    m_nameEdit->setText(patient.name);
    m_sexCombo->setCurrentIndex(m_sexCombo->findData(patient.sex));
    if (m_sexCombo->currentIndex() < 0) {
        m_sexCombo->setCurrentIndex(0);
    }
    m_birthDateEdit->setDate(patient.birthDate.isValid()
                                 ? patient.birthDate
                                 : QDate(2000, 1, 1));
    m_heightSpin->setValue(patient.height);
    m_weightSpin->setValue(patient.weight);
    m_mobileEdit->setText(patient.mobilePhone);
    m_ageSpin->setValue(patient.age);
    m_errorLabel->clear();
}

PatientInput PatientDialog::patient() const
{
    PatientInput result;
    result.id = m_idEdit->text().trimmed();
    result.idCard = m_idCardEdit->text().trimmed();
    result.name = m_nameEdit->text().trimmed();
    result.sex = m_sexCombo->currentData().toInt();
    result.birthDate = m_birthDateEdit->date();
    result.height = m_heightSpin->value();
    result.weight = m_weightSpin->value();
    result.mobilePhone = m_mobileEdit->text().trimmed();
    result.age = m_ageSpin->value();
    return result;
}

bool PatientDialog::validate(const PatientInput &patient,
                             QString *errorMessage,
                             bool requireIdentity)
{
    auto fail = [errorMessage](const QString &message) {
        if (errorMessage) {
            *errorMessage = message;
        }
        return false;
    };

    if (patient.name.trimmed().isEmpty()) {
        return fail(QStringLiteral("请输入患者姓名。"));
    }
    if (patient.birthDate.isValid() && patient.birthDate > QDate::currentDate()) {
        return fail(QStringLiteral("出生日期不能晚于今天。"));
    }

    const QRegularExpression idCardPattern(QStringLiteral("^[0-9]{15}([0-9]{3})?$"));
    if (requireIdentity && !idCardPattern.match(patient.idCard).hasMatch()) {
        return fail(QStringLiteral("身份证号应为 15 位或 18 位数字。"));
    }

    const QRegularExpression mobilePattern(QStringLiteral("^1[3-9][0-9]{9}$"));
    if (requireIdentity && !mobilePattern.match(patient.mobilePhone).hasMatch()) {
        return fail(QStringLiteral("请输入有效的 11 位手机号。"));
    }

    if (patient.height < 0 || patient.weight < 0) {
        return fail(QStringLiteral("身高和体重不能为负数。"));
    }
    return true;
}

void PatientDialog::calculateAge()
{
    const QDate birth = m_birthDateEdit->date();
    int age = QDate::currentDate().year() - birth.year();
    if (QDate::currentDate() < birth.addYears(age)) {
        --age;
    }
    m_ageSpin->setValue(qMax(0, age));
}

void PatientDialog::submit()
{
    const PatientInput input = patient();
    QString message;
    if (!validate(input, &message, !m_editing || !input.idCard.isEmpty())) {
        m_errorLabel->setText(message);
        return;
    }
    accept();
}
