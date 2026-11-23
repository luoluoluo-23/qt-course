#include "patientview.h"
#include "ui_patientview.h"

#include <QMessageBox>
#include <QPushButton>

PatientView::PatientView(QWidget *parent)
    : QWidget(parent), ui(new Ui::PatientView)
{
    ui->setupUi(this);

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
    QMessageBox::information(this, "提示", "患者管理：查找功能下一步实现");
}

void PatientView::onAddClicked()
{
    QMessageBox::information(this, "提示", "患者管理：添加功能下一步实现");
}

void PatientView::onDeleteClicked()
{
    QMessageBox::information(this, "提示", "患者管理：删除功能下一步实现");
}

void PatientView::onModifyClicked()
{
    QMessageBox::information(this, "提示", "患者管理：修改功能下一步实现");
}
