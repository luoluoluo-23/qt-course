#ifndef MASTERVIEW_H
#define MASTERVIEW_H

#include <QString>
#include <QWidget>

namespace Ui { class MasterView; }

class LoginView;
class WelcomeView;
class PatientView;
class PatientEditView;
class DoctorView;
class DepartmentView;

/**
 * @brief 主框架窗口
 *
 * 用 QStackedWidget 以「压栈 / 出栈」的方式管理页面：
 *  - 进入某个页面：new 出来，addWidget 压入栈顶，并显示栈顶（count-1）；
 *  - 点「返回」：先把当前页切到 count-2，再把栈顶那一页 removeWidget + delete。
 * 顶部标题 labelTitle 直接取当前页的 windowTitle()，所以每个页面的
 * windowTitle 就是它显示在标题栏上的文字。
 */
class MasterView : public QWidget
{
    Q_OBJECT
public:
    explicit MasterView(QWidget *parent = nullptr);
    ~MasterView();

private slots:
    // 页面导航：每个槽负责 new 一个页面并压栈
    void goLoginView();
    void goWelcomView();
    void goDepartmentView();
    void goDoctorView();
    void goPatientView();
    void goPatientEditView(int rowNo);

    // 返回上一页（出栈）
    void goPreviousView();

    // 登录成功：记住用户名后进入欢迎页
    void onLoginSuccess();
    // 登录页的「注册」（暂时只弹提示）
    void onRegisterRequested();

    // 顶部按钮的自动连接槽（对象名 btBack / btLogout / stackedWidget）
    void on_btBack_clicked();
    void on_btLogout_clicked();
    void on_stackedWidget_currentChanged(int arg1);

private:
    // 把一个页面压入栈顶并刷新标题
    void pushWidgetToStackView(QWidget *widget);

    Ui::MasterView *ui;

    LoginView *loginView = nullptr;
    WelcomeView *welcomeView = nullptr;
    DepartmentView *departmentView = nullptr;
    DoctorView *doctorView = nullptr;
    PatientView *patientView = nullptr;
    PatientEditView *patientEditView = nullptr;

    QString m_userName;
    QString m_studentNo;
};

#endif // MASTERVIEW_H
