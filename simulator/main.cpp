#include "terminal.h"
int main(int argc, char **argv) {
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);
    theme(app);
    QLockFile lock(dataRoot() + "/sim.lock");
    if (!lock.tryLock(100)) {
        QMessageBox::information(nullptr, "提示", "模拟器已经运行，请切换到柜机窗口。");
        return 0;
    }
    Terminal w;
    w.show();
    return app.exec();
}
