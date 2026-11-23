#include "masterview.h"
#include "ui_masterview.h"

#include "departmentview.h"
#include "doctorview.h"
#include "patientview.h"
#include "welcomeview.h"

#include <QPushButton>
#include <QStackedWidget>

MasterView::MasterView(QWidget *parent)
    : QWidget(parent), ui(new Ui::MasterView)
{
    ui->setupUi(this);

    m_welcome = new WelcomeView(this);
    m_patient = new PatientView(this);
    m_doctor = new DoctorView(this);
    m_department = new DepartmentView(this);

    ui->stackedWidget->addWidget(m_welcome);
    ui->stackedWidget->addWidget(m_patient);
    ui->stackedWidget->addWidget(m_doctor);
    ui->stackedWidget->addWidget(m_department);

    connect(ui->btnBack, &QPushButton::clicked, this, &MasterView::backToWelcome);
    connect(ui->btnLogout, &QPushButton::clicked, this, &MasterView::logoutRequested);

    connect(m_welcome, &WelcomeView::patientClicked, this, &MasterView::showPatient);
    connect(m_welcome, &WelcomeView::doctorClicked, this, &MasterView::showDoctor);
    connect(m_welcome, &WelcomeView::departmentClicked, this, &MasterView::showDepartment);

    ui->stackedWidget->setCurrentWidget(m_welcome);
}

MasterView::~MasterView()
{
    delete ui;
}

void MasterView::setUserInfo(const QString &name, const QString &studentNo)
{
    m_welcome->setUserInfo(name, studentNo);
}

void MasterView::backToWelcome()
{
    ui->stackedWidget->setCurrentWidget(m_welcome);
}

void MasterView::showPatient()
{
    ui->stackedWidget->setCurrentWidget(m_patient);
}

void MasterView::showDoctor()
{
    ui->stackedWidget->setCurrentWidget(m_doctor);
}

void MasterView::showDepartment()
{
    ui->stackedWidget->setCurrentWidget(m_department);
}
