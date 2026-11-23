#include "doctorview.h"
#include "ui_doctorview.h"

#include <QMessageBox>
#include <QPushButton>

DoctorView::DoctorView(QWidget *parent)
    : QWidget(parent), ui(new Ui::DoctorView)
{
    ui->setupUi(this);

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
    QMessageBox::information(this, "提示", "医生管理：查找功能下一步实现");
}

void DoctorView::onAddClicked()
{
    QMessageBox::information(this, "提示", "医生管理：添加功能下一步实现");
}

void DoctorView::onDeleteClicked()
{
    QMessageBox::information(this, "提示", "医生管理：删除功能下一步实现");
}

void DoctorView::onModifyClicked()
{
    QMessageBox::information(this, "提示", "医生管理：修改功能下一步实现");
}
