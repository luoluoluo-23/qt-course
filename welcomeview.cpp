#include "welcomeview.h"
#include "ui_welcomeview.h"

#include <QPushButton>

WelcomeView::WelcomeView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WelcomeView)
{
    ui->setupUi(this);

    // 按钮点击直接转发成同名信号（信号连信号）
    connect(ui->btnDepartment, &QPushButton::clicked, this, &WelcomeView::goDepartmentView);
    connect(ui->btnDoctor, &QPushButton::clicked, this, &WelcomeView::goDoctorView);
    connect(ui->btnPatient, &QPushButton::clicked, this, &WelcomeView::goPatientView);
}

WelcomeView::~WelcomeView()
{
    delete ui;
}

void WelcomeView::setUserInfo(const QString &name, const QString &studentNo)
{
    ui->lbUser->setText(QStringLiteral("当前用户：%1    学号：%2")
                            .arg(name.isEmpty() ? QStringLiteral("-") : name,
                                 studentNo.isEmpty() ? QStringLiteral("-") : studentNo));
}
