#include "patienteditview.h"
#include "ui_patienteditview.h"

#include <QMessageBox>
#include <QPushButton>

PatientEditView::PatientEditView(QWidget *parent)
    : QDialog(parent), ui(new Ui::PatientEditView)
{
    ui->setupUi(this);

    connect(ui->btnSave, &QPushButton::clicked, this, &PatientEditView::onSaveClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &PatientEditView::reject);
}

PatientEditView::~PatientEditView()
{
    delete ui;
}

void PatientEditView::onSaveClicked()
{
    if (ui->editName->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "姓名不能为空");
        return;
    }
    accept();
}
