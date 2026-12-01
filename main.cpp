#include <QApplication>

#include "masterview.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 整个程序只有一个顶层窗口：登录页 / 欢迎页 / 各管理页
    // 都是 MasterView 里 QStackedWidget 的一个页面
    MasterView w;
    w.show();

    return a.exec();
}
