#include "patienteditview.h"
#include "ui_patienteditview.h"

#include "idatabase.h"
#include "patientvalidator.h"

#include <QDataWidgetMapper>
#include <QDebug>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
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
    // 保存前先把界面上填的东西按格式过一遍，不合格就不提交、停在原处
    QString error;
    if (!PatientValidator::isValidName(ui->editName->text(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->editName->setFocus();
        return;
    }
    if (!PatientValidator::isValidIdCard(ui->editIdCard->text(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->editIdCard->setFocus();
        return;
    }
    if (!PatientValidator::isValidMobile(ui->editPhone->text(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->editPhone->setFocus();
        return;
    }
    if (!PatientValidator::isValidBirthDate(ui->deDob->date(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->deDob->setFocus();
        return;
    }
    if (!PatientValidator::isValidHeight(ui->sbHeight->value(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->sbHeight->setFocus();
        return;
    }
    if (!PatientValidator::isValidWeight(ui->sbWeight->value(), &error)) {
        QMessageBox::information(this, QStringLiteral("保存"), error);
        ui->sbWeight->setFocus();
        return;
    }

    // 身份证不允许两个人一样：当前这条记录之外再查到同一个号码就拦下来
    if (!ui->editIdCard->text().trimmed().isEmpty()) {
        QSqlQuery query(IDatabase::getInstance().sqlDatabase());
        query.prepare(QStringLiteral(
            "select count(*) from Patient where ID_CARD = :card and ID <> :id"));
        query.bindValue(":card", ui->editIdCard->text().trimmed());
        query.bindValue(":id", ui->editId->text().trimmed());
        if (query.exec() && query.next() && query.value(0).toInt() > 0) {
            QMessageBox::information(this, QStringLiteral("保存"),
                                     QStringLiteral("这个身份证号已经登记过别的患者了。"));
            ui->editIdCard->setFocus();
            return;
        }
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
