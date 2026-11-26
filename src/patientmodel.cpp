#include "patientmodel.h"

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QSqlRecord>

PatientModel::PatientModel(QObject *parent, QSqlDatabase db)
    : QSqlTableModel(parent, db)
{
    configure();
}

void PatientModel::configure()
{
    setTable(QStringLiteral("Patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);
    setSort(9, Qt::DescendingOrder);
    select();
}

QVariant PatientModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }

    const QString fieldName = record().fieldName(index.column());
    if (role == Qt::DisplayRole) {
        if (fieldName == QStringLiteral("SEX")) {
            const int sex = QSqlTableModel::data(index, Qt::EditRole).toInt();
            if (sex == 1) {
                return QStringLiteral("男");
            }
            if (sex == 2) {
                return QStringLiteral("女");
            }
            return QStringLiteral("未填写");
        }
        if (fieldName == QStringLiteral("HEIGHT")) {
            const double height = QSqlTableModel::data(index, Qt::EditRole).toDouble();
            return height > 0 ? QStringLiteral("%1 cm").arg(height, 0, 'f', 1) : QString();
        }
        if (fieldName == QStringLiteral("WEIGHT")) {
            const double weight = QSqlTableModel::data(index, Qt::EditRole).toDouble();
            return weight > 0 ? QStringLiteral("%1 kg").arg(weight, 0, 'f', 1) : QString();
        }
        if (fieldName == QStringLiteral("CREATEDTIMESTAMP")) {
            const QDateTime dateTime =
                QDateTime::fromString(QSqlTableModel::data(index, Qt::EditRole).toString(),
                                      Qt::ISODate);
            return dateTime.isValid() ? dateTime.toString(QStringLiteral("yyyy-MM-dd HH:mm")) : QString();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (fieldName == QStringLiteral("SEX") || fieldName == QStringLiteral("AGE")
            || fieldName == QStringLiteral("HEIGHT") || fieldName == QStringLiteral("WEIGHT")) {
            return int(Qt::AlignCenter);
        }
    }

    return QSqlTableModel::data(index, role);
}

QVariant PatientModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QSqlTableModel::headerData(section, orientation, role);
    }

    const QString fieldName = record().fieldName(section);
    static const QHash<QString, QString> headers = {
        {QStringLiteral("ID"), QStringLiteral("记录ID")},
        {QStringLiteral("ID_CARD"), QStringLiteral("身份证号")},
        {QStringLiteral("NAME"), QStringLiteral("姓名")},
        {QStringLiteral("SEX"), QStringLiteral("性别")},
        {QStringLiteral("DOB"), QStringLiteral("出生日期")},
        {QStringLiteral("HEIGHT"), QStringLiteral("身高")},
        {QStringLiteral("WEIGHT"), QStringLiteral("体重")},
        {QStringLiteral("MOBILEPHONE"), QStringLiteral("手机号")},
        {QStringLiteral("AGE"), QStringLiteral("年龄")},
        {QStringLiteral("CREATEDTIMESTAMP"), QStringLiteral("创建时间")}
    };
    return headers.value(fieldName, fieldName);
}
