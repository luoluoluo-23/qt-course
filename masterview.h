#ifndef MASTERVIEW_H
#define MASTERVIEW_H

#include <QWidget>

namespace Ui { class MasterView; }

class WelcomeView;
class PatientView;
class DoctorView;
class DepartmentView;

class MasterView : public QWidget
{
    Q_OBJECT
public:
    explicit MasterView(QWidget *parent = nullptr);
    ~MasterView();

    void setUserInfo(const QString &name, const QString &studentNo);

signals:
    void logoutRequested();

private slots:
    void backToWelcome();
    void showPatient();
    void showDoctor();
    void showDepartment();

private:
    Ui::MasterView *ui;
    WelcomeView *m_welcome;
    PatientView *m_patient;
    DoctorView *m_doctor;
    DepartmentView *m_department;
};

#endif // MASTERVIEW_H
