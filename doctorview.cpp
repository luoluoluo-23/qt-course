#include "doctorview.h"
#include "ui_doctorview.h"

#include "idatabase.h"

#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQueryModel>

DoctorView::DoctorView(QWidget *parent)
    : QWidget(parent), ui(new Ui::DoctorView)
{
    ui->setupUi(this);

    // 医生也是选做模块，只读列表，顺便把科室名连出来
    QSqlQueryModel *model = new QSqlQueryModel(this);
    model->setQuery(QStringLiteral(
                        "select d.ID as 编号, d.EMPLOYEE_NO as 工号, d.NAME as 姓名,"
                        " ifnull(p.NAME, d.DEPARTMENT_ID) as 科室"
                        " from Doctor d left join Department p on p.ID = d.DEPARTMENT_ID"),
                    IDatabase::getInstance().sqlDatabase());
    ui->tableView->setModel(model);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    ui->tableView->verticalHeader()->setDefaultSectionSize(28);

    connect(ui->btnSearch, &QPushButton::clicked, this, &DoctorView::onSearchClicked);
    connect(ui->btnAdd, &QPushButton::clicked, this, &DoctorView::onAddClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &DoctorView::onDeleteClicked);
    connect(ui->btnModify, &QPushButton::clicked, this, &DoctorView::onModifyClicked);
}

DoctorView::~DoctorView()
{
    delete ui;
}

void DoctorView::onSearchClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("医生管理是选做模块，当前只提供列表查看"));
}

void DoctorView::onAddClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("医生管理是选做模块，当前只提供列表查看"));
}

void DoctorView::onDeleteClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("医生管理是选做模块，当前只提供列表查看"));
}

void DoctorView::onModifyClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("医生管理是选做模块，当前只提供列表查看"));
}
