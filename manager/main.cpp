#include <QtWidgets>
#include "hub.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);
    Hub hub;QPlainTextEdit log;log.setReadOnly(true);log.setWindowTitle("柜机接入监测");
    QObject::connect(&hub,&Hub::trace,&log,[&](int i,QString d,QString m){log.appendPlainText(station(i)+d+m);});
    log.appendPlainText(hub.start()?"等待模拟器接入":"端口已被占用");log.resize(760,420);log.show();return app.exec();
}
