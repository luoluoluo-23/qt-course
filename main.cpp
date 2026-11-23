#include <QApplication>
#include <QMessageBox>

#include "loginview.h"
#include "masterview.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    LoginView login;
    MasterView master;

    QObject::connect(&login, &LoginView::loginRequested, [&](const QString &user, const QString &pwd) {
        Q_UNUSED(pwd)
        // 下一步：改成 Database::checkLogin() 校验用户名密码
        master.setUserInfo(user, QString());
        master.show();
        login.hide();
    });

    QObject::connect(&login, &LoginView::registerRequested, [&]() {
        QMessageBox::information(&login, "注册", "注册功能下一步接入数据库后实现");
    });

    QObject::connect(&master, &MasterView::logoutRequested, [&]() {
        master.hide();
        login.clearInput();
        login.show();
    });

    login.show();
    return a.exec();
}
