#include "patientpage.h"

#include "databasemanager.h"
#include "patientdialog.h"
#include "patientmodel.h"

#include <QComboBox>
#include <QDate>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QVBoxLayout>

namespace {
class SexDelegate final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &,
                          const QModelIndex &) const override
    {
        auto *editor = new QComboBox(parent);
        editor->addItem(QStringLiteral("未填写"), 0);
        editor->addItem(QStringLiteral("男"), 1);
        editor->addItem(QStringLiteral("女"), 2);
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        auto *combo = qobject_cast<QComboBox *>(editor);
        if (!combo) {
            return;
        }
        int sex = index.data(Qt::EditRole).toInt();
        if (index.data(Qt::DisplayRole).toString() == QStringLiteral("男")) {
            sex = 1;
        } else if (index.data(Qt::DisplayRole).toString() == QStringLiteral("女")) {
            sex = 2;
        }
        combo->setCurrentIndex(qMax(0, combo->findData(sex)));
    }

    void setModelData(QWidget *editor,
                      QAbstractItemModel *model,
                      const QModelIndex &index) const override
    {
        auto *combo = qobject_cast<QComboBox *>(editor);
        if (combo) {
            model->setData(index, combo->currentData(), Qt::EditRole);
        }
    }
};
}

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(34, 26, 34, 30);
    rootLayout->setSpacing(14);

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(10);
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(
        QStringLiteral("输入姓名、身份证号或手机号进行查询"));
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setMinimumWidth(310);

    auto *searchButton = new QPushButton(QStringLiteral("查找"), this);
    auto *addButton = new QPushButton(QStringLiteral("添加"), this);
    addButton->setObjectName(QStringLiteral("PrimaryButton"));
    auto *deleteButton = new QPushButton(QStringLiteral("删除"), this);
    deleteButton->setObjectName(QStringLiteral("DangerButton"));
    auto *editButton = new QPushButton(QStringLiteral("修改"), this);

    toolbar->addWidget(m_searchEdit);
    toolbar->addWidget(searchButton);
    toolbar->addStretch();
    toolbar->addWidget(addButton);
    toolbar->addWidget(deleteButton);
    toolbar->addWidget(editButton);
    rootLayout->addLayout(toolbar);

    m_model = new PatientModel(this, DatabaseManager::instance().database());
    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);
    m_proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setDynamicSortFilter(true);

    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSortingEnabled(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setItemDelegateForColumn(3, new SexDelegate(m_table));
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_table->setColumnWidth(1, 174);
    m_table->setColumnWidth(7, 122);
    m_table->setColumnHidden(0, true);
    m_table->setTextElideMode(Qt::ElideRight);
    rootLayout->addWidget(m_table, 1);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("MutedLabel"));
    rootLayout->addWidget(m_statusLabel);

    connect(searchButton, &QPushButton::clicked,
            this, [this]() { applySearch(m_searchEdit->text()); });
    connect(m_searchEdit, &QLineEdit::textChanged, this, &PatientPage::applySearch);
    connect(addButton, &QPushButton::clicked, this, &PatientPage::addPatient);
    connect(editButton, &QPushButton::clicked, this, &PatientPage::editPatient);
    connect(deleteButton, &QPushButton::clicked, this, &PatientPage::deletePatient);
    connect(m_table, &QTableView::doubleClicked,
            this, [this](const QModelIndex &) { editPatient(); });
    connect(m_proxy, &QAbstractItemModel::rowsInserted, this, &PatientPage::updateStatus);
    connect(m_proxy, &QAbstractItemModel::rowsRemoved, this, &PatientPage::updateStatus);
    connect(m_proxy, &QAbstractItemModel::modelReset, this, &PatientPage::updateStatus);
    connect(m_proxy, &QAbstractItemModel::layoutChanged, this, &PatientPage::updateStatus);

    refresh();
}

void PatientPage::setUser(const QString &userId)
{
    m_userId = userId;
}

void PatientPage::refresh()
{
    if (!m_model->select()) {
        QMessageBox::critical(this,
                              QStringLiteral("读取失败"),
                              QStringLiteral("患者列表读取失败：%1")
                                  .arg(m_model->lastError().text()));
        return;
    }
    while (m_model->canFetchMore()) {
        m_model->fetchMore();
    }
    updateStatus();
}

void PatientPage::searchForDemo(const QString &text)
{
    m_searchEdit->setText(text);
    applySearch(text);
}

void PatientPage::applySearch(const QString &text)
{
    m_proxy->setFilterFixedString(text.trimmed());
    updateStatus();
}

void PatientPage::updateStatus()
{
    const int sourceCount = m_model ? m_model->rowCount() : 0;
    const int visibleCount = m_proxy ? m_proxy->rowCount() : 0;
    if (!m_searchEdit || m_searchEdit->text().trimmed().isEmpty()) {
        m_statusLabel->setText(
            QStringLiteral("共 %1 条患者记录。双击一行或选择后点击“修改”。").arg(sourceCount));
        return;
    }
    if (visibleCount == 0) {
        m_statusLabel->setText(QStringLiteral("查询无结果，请检查姓名、身份证号或手机号。"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #b45309;"));
        return;
    }
    m_statusLabel->setStyleSheet(QString());
    m_statusLabel->setText(QStringLiteral("查询结果：%1 条。").arg(visibleCount));
}

int PatientPage::selectedSourceRow() const
{
    const QModelIndex proxyIndex = m_table->currentIndex();
    if (!proxyIndex.isValid()) {
        return -1;
    }
    return m_proxy->mapToSource(proxyIndex).row();
}

bool PatientPage::loadPatientRow(int sourceRow, QString *id, QString *idCard, QString *name,
                                 int *sex, QDate *birthDate, double *height, double *weight,
                                 QString *mobilePhone, int *age) const
{
    if (sourceRow < 0 || sourceRow >= m_model->rowCount()) {
        return false;
    }
    const QSqlRecord row = m_model->record(sourceRow);
    *id = row.value(QStringLiteral("ID")).toString();
    *idCard = row.value(QStringLiteral("ID_CARD")).toString();
    *name = row.value(QStringLiteral("NAME")).toString();
    *sex = row.value(QStringLiteral("SEX")).toInt();
    *birthDate = QDate::fromString(row.value(QStringLiteral("DOB")).toString(), Qt::ISODate);
    if (!birthDate->isValid()) {
        *birthDate = QDate(2000, 1, 1);
    }
    *height = row.value(QStringLiteral("HEIGHT")).toDouble();
    *weight = row.value(QStringLiteral("WEIGHT")).toDouble();
    *mobilePhone = row.value(QStringLiteral("MOBILEPHONE")).toString();
    *age = row.value(QStringLiteral("AGE")).toInt();
    return true;
}

void PatientPage::addPatient()
{
    PatientDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const PatientInput input = dialog.patient();

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral(
        "INSERT INTO Patient(ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
        "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(input.id);
    query.addBindValue(input.idCard);
    query.addBindValue(input.name);
    query.addBindValue(input.sex);
    query.addBindValue(input.birthDate.toString(Qt::ISODate));
    query.addBindValue(input.height);
    query.addBindValue(input.weight);
    query.addBindValue(input.mobilePhone);
    query.addBindValue(input.age);
    query.addBindValue(DatabaseManager::nowText());
    if (!query.exec()) {
        QMessageBox::warning(
            this,
            QStringLiteral("新增失败"),
            QStringLiteral("患者记录未写入数据库，可能是身份证号重复。\n%1")
                .arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().logEvent(
        m_userId, QStringLiteral("新增患者：%1").arg(input.name));
    refresh();
    m_searchEdit->setText(input.name);
    m_table->selectRow(0);
}

void PatientPage::editPatient()
{
    const int sourceRow = selectedSourceRow();
    if (sourceRow < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要修改的患者。"));
        return;
    }

    PatientInput input;
    if (!loadPatientRow(sourceRow, &input.id, &input.idCard, &input.name, &input.sex,
                        &input.birthDate, &input.height, &input.weight,
                        &input.mobilePhone, &input.age)) {
        return;
    }

    PatientDialog dialog(this);
    dialog.setPatient(input, true);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    input = dialog.patient();

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, HEIGHT = ?, "
        "WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    query.addBindValue(input.idCard);
    query.addBindValue(input.name);
    query.addBindValue(input.sex);
    query.addBindValue(input.birthDate.toString(Qt::ISODate));
    query.addBindValue(input.height);
    query.addBindValue(input.weight);
    query.addBindValue(input.mobilePhone);
    query.addBindValue(input.age);
    query.addBindValue(input.id);
    if (!query.exec()) {
        QMessageBox::warning(this,
                             QStringLiteral("修改失败"),
                             QStringLiteral("数据库更新失败：%1").arg(query.lastError().text()));
        return;
    }
    if (query.numRowsAffected() == 0) {
        QMessageBox::warning(this, QStringLiteral("修改失败"), QStringLiteral("未找到对应患者记录。"));
        return;
    }

    DatabaseManager::instance().logEvent(
        m_userId, QStringLiteral("修改患者：%1").arg(input.name));
    refresh();
    m_searchEdit->setText(input.name);
}

void PatientPage::deletePatient()
{
    const int sourceRow = selectedSourceRow();
    if (sourceRow < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的患者。"));
        return;
    }

    PatientInput input;
    if (!loadPatientRow(sourceRow, &input.id, &input.idCard, &input.name, &input.sex,
                        &input.birthDate, &input.height, &input.weight,
                        &input.mobilePhone, &input.age)) {
        return;
    }

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        QStringLiteral("确认删除"),
        QStringLiteral("确定删除患者“%1”吗？删除后无法撤销。").arg(input.name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    query.addBindValue(input.id);
    if (!query.exec() || query.numRowsAffected() == 0) {
        QMessageBox::warning(
            this,
            QStringLiteral("删除失败"),
            QStringLiteral("数据库未删除记录：%1").arg(query.lastError().text()));
        return;
    }

    DatabaseManager::instance().logEvent(
        m_userId, QStringLiteral("删除患者：%1").arg(input.name));
    refresh();
    updateStatus();
}
