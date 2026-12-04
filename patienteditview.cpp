#include "patienteditview.h"
#include "ui_patienteditview.h"

#include "idatabase.h"

#include <QDataWidgetMapper>
#include <QDebug>
#include <QMessageBox>
#include <QSqlError>
#include <QPushButton>
#include <QSqlTableModel>

PatientEditView::PatientEditView(QWidget *parent, int rowNo)
    : QWidget(parent)
    , ui(new Ui::PatientEditView)
{
    ui->setupUi(this);

    QSqlTableModel *patientTabModel = IDatabase::getInstance().patientTabModel;

    // QDataWidgetMapper 负责「模型里的一行」和「界面上一堆控件」之间的双向映射
    dataMapper = new QDataWidgetMapper(this);
    dataMapper->setModel(patientTabModel);
    dataMapper->setSubmitPolicy(QDataWidgetMapper::ManualSubmit); //点保存时统一提交

    // 每个控件对应表里的哪个字段，用 fieldIndex 按字段名取，免得依赖列的先后顺序
    dataMapper->addMapping(ui->editId,      patientTabModel->fieldIndex("ID"));
    dataMapper->addMapping(ui->editName,    patientTabModel->fieldIndex("NAME"));
    dataMapper->addMapping(ui->editIdCard,  patientTabModel->fieldIndex("ID_CARD"));
    dataMapper->addMapping(ui->cbSex,       patientTabModel->fieldIndex("SEX"), "currentIndex");
    dataMapper->addMapping(ui->deDob,       patientTabModel->fieldIndex("DOB"));
    dataMapper->addMapping(ui->sbHeight,    patientTabModel->fieldIndex("HEIGHT"));
    dataMapper->addMapping(ui->sbWeight,    patientTabModel->fieldIndex("WEIGHT"));
    dataMapper->addMapping(ui->editPhone,   patientTabModel->fieldIndex("MOBILEPHONE"));
    dataMapper->addMapping(ui->editCreated, patientTabModel->fieldIndex("CREATEDTIMESTAMP"));

    // 显示模型里的第 rowNo 行：添加时是刚插入的空行，修改时是当前选中行
    dataMapper->setCurrentIndex(rowNo);

    connect(ui->btnSave, &QPushButton::clicked, this, &PatientEditView::onSaveClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &PatientEditView::onCancelClicked);
}

PatientEditView::~PatientEditView()
{
    delete ui;
}

void PatientEditView::onSaveClicked()
{
    // 姓名是唯一必填项，空着就不让提交（NOT NULL 之外先拦一层）
    if (ui->editName->text().trimmed().isEmpty()) {
        QMessageBox::information(this, QStringLiteral("保存"),
                                 QStringLiteral("姓名不能为空。"));
        ui->editName->setFocus();
        return;
    }

    // 先把界面上的值收进模型，再把模型里的改动真正写进数据库
    dataMapper->submit();
    if (!IDatabase::getInstance().submitPatientEdit()) {
        // 提交失败时留在本页，把数据库给的错误原样告诉用户
        QMessageBox::warning(this, QStringLiteral("保存"),
                             QStringLiteral("保存失败：") +
                                 IDatabase::getInstance().patientTabModel->lastError().text());
        return;
    }
    emit goPreviousView();
}

void PatientEditView::onCancelClicked()
{
    // 放弃模型里的改动（添加时会把刚插入的那条空记录也撤掉）
    IDatabase::getInstance().revertPatientEdit();
    emit goPreviousView();
}
