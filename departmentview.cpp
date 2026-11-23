#include "departmentview.h"
#include "ui_departmentview.h"

#include <QMessageBox>
#include <QPushButton>

DepartmentView::DepartmentView(QWidget *parent)
    : QWidget(parent), ui(new Ui::DepartmentView)
{
    ui->setupUi(this);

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
    QMessageBox::information(this, "提示", "科室管理：查找功能下一步实现");
}

void DepartmentView::onAddClicked()
{
    QMessageBox::information(this, "提示", "科室管理：添加功能下一步实现");
}

void DepartmentView::onDeleteClicked()
{
    QMessageBox::information(this, "提示", "科室管理：删除功能下一步实现");
}

void DepartmentView::onModifyClicked()
{
    QMessageBox::information(this, "提示", "科室管理：修改功能下一步实现");
}
