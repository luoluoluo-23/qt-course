#include "patientview.h"
#include "ui_patientview.h"

#include "idatabase.h"

#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QStyledItemDelegate>

// 数据库里 SEX 存的是 0/1，表格里显示成 男/女
class SexDelegate : public QStyledItemDelegate
{
public:
    explicit SexDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    QString displayText(const QVariant &value, const QLocale &locale) const override
    {
        Q_UNUSED(locale)
        if (value.isNull())
            return QString();
        return value.toInt() == 0 ? QStringLiteral("男") : QStringLiteral("女");
    }
};

PatientView::PatientView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientView)
{
    ui->setupUi(this);

    // 患者表的模型放在 IDatabase 单例里，这个页面只是把它接到 tableView 上
    IDatabase &iDatabase = IDatabase::getInstance();
    if (iDatabase.initPatientModel()) {
        ui->tableView->setModel(iDatabase.patientTabModel);
        ui->tableView->setSelectionModel(iDatabase.thePatientSelection);
        ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);   //一次选中一行
        ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);  //只能选一行
        ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);    //不允许在表格里直接改
        ui->tableView->setAlternatingRowColors(true);                         //隔行变色
        ui->tableView->setItemDelegateForColumn(iDatabase.patientTabModel->fieldIndex("SEX"),
                                                new SexDelegate(ui->tableView)); //性别显示成男/女
    }

    connect(ui->btnSearch, &QPushButton::clicked, this, &PatientView::onSearchClicked);
    connect(ui->btnAdd, &QPushButton::clicked, this, &PatientView::onAddClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &PatientView::onDeleteClicked);
    connect(ui->btnModify, &QPushButton::clicked, this, &PatientView::onModifyClicked);
}

PatientView::~PatientView()
{
    delete ui;
}

void PatientView::onSearchClicked()
{
    // %1 是输入关键字，前后各一个 % 就是模糊查询（SQL 的 like 通配符）
    QString filter = QString("name like '%%1%'").arg(ui->editSearch->text());
    IDatabase::getInstance().searchPatient(filter);
}

void PatientView::onAddClicked()
{
    // 先在模型末尾插入一条空记录（ID 和创建时间由 IDatabase 自动填），
    // 再把这一行的行号传给编辑页
    int row = IDatabase::getInstance().addNewPatient();
    emit goPatientEditView(row);
}

void PatientView::onDeleteClicked()
{
    IDatabase::getInstance().deleteCurrentPatient();
}

void PatientView::onModifyClicked()
{
    // 修改当前选中的那一行
    int row = IDatabase::getInstance().thePatientSelection->currentIndex().row();
    emit goPatientEditView(row);
}
