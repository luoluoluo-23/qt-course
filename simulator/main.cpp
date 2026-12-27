#include <QtWidgets>
#include "peer.h"
int main(int argc,char **argv){
    QApplication app(argc,argv);QWidget w;auto col=new QVBoxLayout(&w);w.setWindowTitle("柜机模拟器");
    for(int i=0;i<3;++i){auto p=new Peer(i,&w);auto b=new QPushButton(station(i)+" · 连接中");col->addWidget(b);
        QObject::connect(p,&Peer::status,b,[b,i](bool on){b->setText(station(i)+(on?" · 在线":" · 离线"));});
        QObject::connect(b,&QPushButton::clicked,p,[p]{p->enable(!p->enabled);});}
    w.resize(320,240);w.show();return app.exec();
}
