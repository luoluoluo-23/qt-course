#ifndef WELCOMEVIEW_H
#define WELCOMEVIEW_H

#include <QWidget>

namespace Ui { class WelcomeView; }

class WelcomeView : public QWidget
{
    Q_OBJECT
public:
    explicit WelcomeView(QWidget *parent = nullptr);
    ~WelcomeView();

    void setUserInfo(const QString &name, const QString &studentNo);

signals:
    // 三个入口按钮：本页面只管发信号，往哪个页面跳由 MasterView 决定
    void goDepartmentView();
    void goDoctorView();
    void goPatientView();

private:
    Ui::WelcomeView *ui;
};

#endif // WELCOMEVIEW_H
