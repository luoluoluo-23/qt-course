#include "welcomeview.h"
#include "ui_welcomeview.h"

#include <QPushButton>

WelcomeView::WelcomeView(QWidget *parent)
    : QWidget(parent), ui(new Ui::WelcomeView)
{
    ui->setupUi(this);

    connect(ui->btnDepartment, &QPushButton::clicked, this, &WelcomeView::departmentClicked);
    connect(ui->btnDoctor, &QPushButton::clicked, this, &WelcomeView::doctorClicked);
    connect(ui->btnPatient, &QPushButton::clicked, this, &WelcomeView::patientClicked);
}

WelcomeView::~WelcomeView()
{
    delete ui;
}

void WelcomeView::setUserInfo(const QString &name, const QString &studentNo)
{
    ui->lbUser->setText(QString("当前用户：%1    学号：%2")
                            .arg(name.isEmpty() ? "-" : name,
                                 studentNo.isEmpty() ? "-" : studentNo));
}
