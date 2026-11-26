#pragma once

#include <QSqlTableModel>

class PatientModel final : public QSqlTableModel
{
    Q_OBJECT

public:
    explicit PatientModel(QObject *parent = nullptr, QSqlDatabase db = QSqlDatabase());

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section,
                        Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void configure();
};

