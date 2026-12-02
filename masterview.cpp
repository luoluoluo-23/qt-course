#include "masterview.h"
#include "ui_masterview.h"

#include "departmentview.h"
#include "doctorview.h"
#include "idatabase.h"
#include "loginview.h"
#include "patienteditview.h"
#include "patientview.h"
#include "welcomeview.h"

#include <QDebug>
#include <QMessageBox>
#include <QStackedWidget>

MasterView::MasterView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MasterView)
{
    ui->setupUi(this);

    // 数据库对象在这里实例化一次（单例），之后所有页面共用这一个连接
    IDatabase::getInstance();

    // 学号先写死，等接上数据库后改成从 User 表里读
    m_studentNo = QStringLiteral("2024414300219");

    // 槽名 on_stackedWidget_currentChanged / on_btBack_clicked 由 Qt 自动连接，
    // 不需要手写 connect。
    goLoginView();
}

MasterView::~MasterView()
{
    delete ui;
}

void MasterView::pushWidgetToStackView(QWidget *widget)
{
    ui->stackedWidget->addWidget(widget);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count - 1); //总是显示最新加入的View
    ui->labelTitle->setText(widget->windowTitle());
}

void MasterView::goLoginView()
{
    qDebug() << "goLoginView";
    loginView = new LoginView(this);
    pushWidgetToStackView(loginView);

    connect(loginView, SIGNAL(loginSuccess()), this, SLOT(onLoginSuccess()));
    connect(loginView, SIGNAL(registerRequested()), this, SLOT(onRegisterRequested()));
}

void MasterView::onRegisterRequested()
{
    QMessageBox::information(this, QStringLiteral("注册"),
                             QStringLiteral("注册功能下一步接入数据库后实现"));
}

void MasterView::onLoginSuccess()
{
    const QString user = loginView->userName();

    // 登录成功后从 User 表里取 FULLNAME / STUDENT_NO，显示在欢迎页上
    const QStringList info = IDatabase::getInstance().userInfo(user);
    if (info.size() >= 2) {
        m_userName = info.at(0);
        m_studentNo = info.at(1);
    } else {
        m_userName = user;
    }

    goWelcomView();
}

void MasterView::goWelcomView()
{
    qDebug() << "goWelcomeView";
    welcomeView = new WelcomeView(this);
    welcomeView->setUserInfo(m_userName, m_studentNo);
    pushWidgetToStackView(welcomeView);

    connect(welcomeView, SIGNAL(goDepartmentView()), this, SLOT(goDepartmentView()));
    connect(welcomeView, SIGNAL(goDoctorView()), this, SLOT(goDoctorView()));
    connect(welcomeView, SIGNAL(goPatientView()), this, SLOT(goPatientView()));
}

void MasterView::goDepartmentView()
{
    qDebug() << "goDepartmentView";
    departmentView = new DepartmentView(this);
    pushWidgetToStackView(departmentView);
}

void MasterView::goDoctorView()
{
    qDebug() << "goDoctorView";
    doctorView = new DoctorView(this);
    pushWidgetToStackView(doctorView);
}

void MasterView::goPatientView()
{
    qDebug() << "goPatientView";
    patientView = new PatientView(this);
    pushWidgetToStackView(patientView);

    connect(patientView, SIGNAL(goPatientEditView()), this, SLOT(goPatientEditView()));
}

void MasterView::goPatientEditView()
{
    qDebug() << "goPatientEditView";
    patientEditView = new PatientEditView(this);
    pushWidgetToStackView(patientEditView);

    // 保存或取消都回到上一页（患者管理）
    connect(patientEditView, SIGNAL(saved()), this, SLOT(goPreviousView()));
    connect(patientEditView, SIGNAL(canceled()), this, SLOT(goPreviousView()));
}

void MasterView::goPreviousView()
{
    int count = ui->stackedWidget->count();
    if (count > 1) {
        ui->stackedWidget->setCurrentIndex(count - 2);
        ui->labelTitle->setText(ui->stackedWidget->currentWidget()->windowTitle());

        QWidget *widget = ui->stackedWidget->widget(count - 1);
        ui->stackedWidget->removeWidget(widget);
        delete widget;
    }
}

void MasterView::on_btBack_clicked()
{
    goPreviousView();
}

void MasterView::on_btLogout_clicked()
{
    // 注销：直接出栈回到登录页（登录页本来就在栈底），
    // 不要调 goLoginView()，那样会再 new 一个新的登录页
    goPreviousView();
}

void MasterView::on_stackedWidget_currentChanged(int arg1)
{
    Q_UNUSED(arg1)

    int count = ui->stackedWidget->count();
    ui->btBack->setEnabled(count > 1);

    QWidget *current = ui->stackedWidget->currentWidget();
    if (current == nullptr)
        return;

    // 只有欢迎页显示「注销」，其它页面的注销没有意义
    const QString title = current->windowTitle();
    if (title == QStringLiteral("欢迎")) {
        ui->btLogout->setEnabled(true);
        ui->btBack->setEnabled(false);
    } else {
        ui->btLogout->setEnabled(false);
    }
}
