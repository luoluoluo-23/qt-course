#include <QtTest>
#include "hub.h"
#include "peer.h"
class Tests:public QObject {
    Q_OBJECT
private slots:
    void initTestCase(){qputenv("LOCKER_PORT","49632");}
    void frames(){
        QTcpSocket socket;Wire w(&socket,-1,this);int accepted=0,rejected=0;
        connect(&w,&Wire::received,this,[&]{++accepted;});connect(&w,&Wire::invalid,this,[&]{++rejected;});
        auto frame=[](int seq){return QJsonDocument(Json{{"deviceId",1},{"type","hello"},{"sessionId","abc"},
            {"seq",seq},{"requestId",""},{"timestamp","2026-12-27T08:10:01.000Z"},{"payload",Json{}}}).toJson(QJsonDocument::Compact)+'\n';};
        w.feed(frame(1).left(8));QCOMPARE(accepted,0);
        w.feed(frame(1).mid(8)+frame(2)+frame(2)+"bad\n");QCOMPARE(accepted,2);QCOMPARE(rejected,2);
    }
    void network(){
        Hub hub;QVERIFY(hub.start());int pulses=0;QString log;
        connect(&hub,&Hub::trace,this,[&](int,QString,QString msg){if(msg.contains("heartbeat"))++pulses;log+=msg;});
        Peer a(0,nullptr),b(1,nullptr),c(2,nullptr);
        QTRY_VERIFY(a.online&&b.online&&c.online);QTRY_VERIFY(pulses>=3);
        a.send("check",{{"code","987612"}});QTRY_VERIFY(log.contains("******"));QVERIFY(!log.contains("987612"));
        b.enable(false);QTRY_VERIFY(!hub.online(1));QVERIFY(hub.online(0)&&hub.online(2));
        b.enable(true);QTRY_VERIFY(b.online);QVERIFY(hub.online(1));
    }
};
QTEST_GUILESS_MAIN(Tests)
#include "tests.moc"
