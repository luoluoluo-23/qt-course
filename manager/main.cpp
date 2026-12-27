#include "dashboard.h"
int main(int argc, char **argv) {
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    theme(app);
    QLockFile lock(dataRoot() + "/manager.lock");
    if (!lock.tryLock(100)) {
        QMessageBox::information(nullptr, "提示", "管理端已启动，请切换到已有窗口。");
        return 0;
    }
    if (!login(nullptr, true))
        return 0;
    Controller control;
    if (!control.start(dataRoot() + "/locker.db")) {
        QMessageBox::critical(nullptr, "无法启动", control.error);
        return 1;
    }
    control.store.audit(-1, -1, "管理员", "登录");
    Dashboard w(&control);
    w.show();
    if (!app.arguments().contains("--manager-only"))
        w.startSimulator();
    return app.exec();
}
