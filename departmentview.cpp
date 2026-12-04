#include "departmentview.h"
#include "ui_departmentview.h"

#include "idatabase.h"

#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQueryModel>

DepartmentView::DepartmentView(QWidget *parent)
    : QWidget(parent), ui(new Ui::DepartmentView)
{
    ui->setupUi(this);

    // 科室是选做模块，这里先做成只读列表：直接查 Department 表
    QSqlQueryModel *model = new QSqlQueryModel(this);
    model->setQuery(QStringLiteral("select ID as 编号, NAME as 名称 from Department"),
                    IDatabase::getInstance().sqlDatabase());
    ui->tableView->setModel(model);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    ui->tableView->verticalHeader()->setDefaultSectionSize(28);

    connect(ui->btnSearch, &QPushButton::clicked, this, &DepartmentView::onSearchClicked);
    connect(ui->btnAdd, &QPushButton::clicked, this, &DepartmentView::onAddClicked);
    connect(ui->btnDelete, &QPushButton::clicked, this, &DepartmentView::onDeleteClicked);
    connect(ui->btnModify, &QPushButton::clicked, this, &DepartmentView::onModifyClicked);
}

DepartmentView::~DepartmentView()
{
    delete ui;
}

void DepartmentView::onSearchClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("科室管理是选做模块，当前只提供列表查看"));
}

void DepartmentView::onAddClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("科室管理是选做模块，当前只提供列表查看"));
}

void DepartmentView::onDeleteClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("科室管理是选做模块，当前只提供列表查看"));
}

void DepartmentView::onModifyClicked()
{
    QMessageBox::information(this, QStringLiteral("提示"),
                             QStringLiteral("科室管理是选做模块，当前只提供列表查看"));
}
