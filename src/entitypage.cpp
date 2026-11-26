#include "entitypage.h"

#include "databasemanager.h"

#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSqlError>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

EntityPage::EntityPage(const QString &description,
                       const QString &query,
                       const QStringList &headers,
                       QWidget *parent)
    : QWidget(parent)
    , m_query(query)
    , m_headers(headers)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(34, 28, 34, 30);
    rootLayout->setSpacing(14);

    auto *top = new QHBoxLayout;
    auto *tip = new QLabel(description, this);
    tip->setObjectName(QStringLiteral("MutedLabel"));
    auto *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    top->addWidget(tip);
    top->addStretch();
    top->addWidget(refreshButton);
    rootLayout->addLayout(top);

    m_model = new QSqlQueryModel(this);
    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    rootLayout->addWidget(m_table, 1);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("MutedLabel"));
    rootLayout->addWidget(m_statusLabel);

    connect(refreshButton, &QPushButton::clicked, this, &EntityPage::refresh);
    connect(m_model, &QAbstractItemModel::modelReset, this, &EntityPage::updateStatus);
    refresh();
}

void EntityPage::refresh()
{
    m_model->setQuery(m_query, DatabaseManager::instance().database());
    if (m_model->lastError().isValid()) {
        m_statusLabel->setStyleSheet(QStringLiteral("color: #b42318;"));
        m_statusLabel->setText(QStringLiteral("读取失败：%1").arg(m_model->lastError().text()));
        return;
    }
    for (int i = 0; i < m_headers.size() && i < m_model->columnCount(); ++i) {
        m_model->setHeaderData(i, Qt::Horizontal, m_headers.at(i));
    }
    updateStatus();
}

void EntityPage::updateStatus()
{
    m_statusLabel->setStyleSheet(QString());
    m_statusLabel->setText(QStringLiteral("共 %1 条记录（选做模块，用于展示外键关联数据）。")
                               .arg(m_proxy->rowCount()));
}
