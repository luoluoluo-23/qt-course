#include "controller.h"
#include "cabinet.h"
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
    void workflow(){
        QTemporaryDir tmp;QVERIFY(tmp.isValid());const QString db=tmp.filePath("test.db");
        {
            Controller c;QVERIFY2(c.start(db),qPrintable(c.error));Cabinet a(0,tmp.path());
            QTRY_VERIFY(a.ready);auto &s=c.sites[0];QVERIFY(s.late[0]);
            a.submit("pickup",{{"code","582414"}});QTRY_VERIFY(a.info.contains("无效"));QCOMPARE(a.active,-1);
            a.submit("pickup",{{"code","582314"}});QTRY_COMPARE(s.active,2);
            a.closeDoor(true);QTRY_COMPARE(s.active,-1);QVERIFY(!s.tracking[2].isEmpty());
            a.submit("pickup",{{"code","582314"}});QTRY_COMPARE(s.active,2);
            a.moveItem();a.blockNext=true;a.closeDoor();QTRY_VERIFY(s.jam);
            a.peer.enable(false);QTRY_VERIFY(!s.ready);a.closeDoor();a.peer.enable(true);
            QTRY_VERIFY(a.ready&&s.ready&&s.active<0);QVERIFY(s.tracking[2].isEmpty());
            a.submit("pickup",{{"code","582314"}});QTRY_VERIFY(a.info.contains("无效"));
            a.submit("deposit",{{"tracking","TEST-901"},{"size",2}});QTRY_COMPARE(s.active,20);
            a.moveItem();a.closeDoor();QTRY_COMPARE(s.tracking[20],QString("TEST-901"));
            QString pin=c.store.one("SELECT code FROM parcel WHERE tracking='TEST-901'").toString();
            QCOMPARE(pin.size(),6);QTRY_VERIFY(a.notice.contains(pin));
            a.submit("deposit",{{"tracking","TEST-901"},{"size",1}});QTRY_VERIFY(a.info.contains("已使用"));
            QVERIFY(!c.remote(0,1,"").isEmpty());a.dropNext=true;QVERIFY(c.remote(0,1,"测试超时").isEmpty());
            QTRY_VERIFY(a.info.contains("取消预留"));QVERIFY(s.ready&&s.active<0);
            QVERIFY(c.remote(0,1,"巡检").isEmpty());QTRY_COMPARE(s.active,1);a.closeDoor();QTRY_COMPARE(s.active,-1);
            QVERIFY(c.store.error.isEmpty());
        }
        Controller restarted;QVERIFY(restarted.start(db));Cabinet a(0,tmp.path());QTRY_VERIFY(a.ready);
        QCOMPARE(restarted.sites[0].tracking[20],QString("TEST-901"));QVERIFY(restarted.sites[0].tracking[2].isEmpty());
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
