#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QSortFilterProxyModel;
class QSqlQueryModel;
class QTableView;

class EntityPage final : public QWidget
{
    Q_OBJECT

public:
    explicit EntityPage(const QString &description,
                        const QString &query,
                        const QStringList &headers,
                        QWidget *parent = nullptr);

    void refresh();

private:
    void updateStatus();

    QString m_query;
    QStringList m_headers;
    QSqlQueryModel *m_model = nullptr;
    QSortFilterProxyModel *m_proxy = nullptr;
    QTableView *m_table = nullptr;
    QLabel *m_statusLabel = nullptr;
};

