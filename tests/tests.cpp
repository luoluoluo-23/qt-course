#include "dashboard.h"
#include "terminal.h"
#include "controller.h"
#include "cabinet.h"
#include <QtTest>
#include "hub.h"
#include "peer.h"
class Tests : public QObject {
    Q_OBJECT
  private slots:
    void initTestCase() { qputenv("LOCKER_PORT", "49632"); }
    void frames() {
        QTcpSocket socket;
        Wire w(&socket, -1, this);
        int accepted = 0, rejected = 0;
        connect(&w, &Wire::received, this, [&] { ++accepted; });
        connect(&w, &Wire::invalid, this, [&] { ++rejected; });
        auto frame = [](int seq) {
            return QJsonDocument(Json{{"deviceId", 1},
                                      {"type", "hello"},
                                      {"sessionId", "abc"},
                                      {"seq", seq},
                                      {"requestId", ""},
                                      {"timestamp", "2026-12-27T08:10:01.000Z"},
                                      {"payload", Json{}}})
                       .toJson(QJsonDocument::Compact) +
                   '\n';
        };
        w.feed(frame(1).left(8));
        QCOMPARE(accepted, 0);
        w.feed(frame(1).mid(8) + frame(2) + frame(2) + "bad\n");
        QCOMPARE(accepted, 2);
        QCOMPARE(rejected, 2);
    }
    void workflow() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString db = tmp.filePath("test.db");
        {
            Controller c;
            QVERIFY2(c.start(db), qPrintable(c.error));
            Cabinet a(0, tmp.path());
            QTRY_VERIFY(a.ready);
            auto &s = c.sites[0];
            QVERIFY(s.late[0]);
            a.submit("pickup", {{"code", "582414"}});
            QTRY_VERIFY(a.info.contains("无效"));
            QCOMPARE(a.active, -1);
            a.submit("pickup", {{"code", "582314"}});
            QTRY_COMPARE(s.active, 2);
            a.closeDoor(true);
            QTRY_COMPARE(s.active, -1);
            QVERIFY(!s.tracking[2].isEmpty());
            a.submit("pickup", {{"code", "582314"}});
            QTRY_COMPARE(s.active, 2);
            a.moveItem();
            a.blockNext = true;
            a.closeDoor();
            QTRY_VERIFY(s.jam);
            a.peer.enable(false);
            QTRY_VERIFY(!s.ready);
            a.closeDoor();
            a.peer.enable(true);
            QTRY_VERIFY(a.ready && s.ready && s.active < 0);
            QVERIFY(s.tracking[2].isEmpty());
            a.submit("pickup", {{"code", "582314"}});
            QTRY_VERIFY(a.info.contains("无效"));
            a.submit("deposit", {{"tracking", "TEST-901"}, {"size", 2}});
            QTRY_COMPARE(s.active, 20);
            a.moveItem();
            a.closeDoor();
            QTRY_COMPARE(s.tracking[20], QString("TEST-901"));
            QString pin = c.store.one("SELECT code FROM parcel WHERE tracking='TEST-901'").toString();
            QCOMPARE(pin.size(), 6);
            QTRY_VERIFY(a.notice.contains(pin));
            a.submit("deposit", {{"tracking", "TEST-901"}, {"size", 1}});
            QTRY_VERIFY(a.info.contains("已使用"));
            QVERIFY(!c.remote(0, 1, "").isEmpty());
            a.dropNext = true;
            QVERIFY(c.remote(0, 1, "测试超时").isEmpty());
            QTRY_VERIFY(a.info.contains("取消预留"));
            QVERIFY(s.ready && s.active < 0);
            QVERIFY(c.remote(0, 1, "巡检").isEmpty());
            QTRY_COMPARE(s.active, 1);
            a.closeDoor();
            QTRY_COMPARE(s.active, -1);
            QVERIFY(c.store.error.isEmpty());
        }
        Controller restarted;
        QVERIFY(restarted.start(db));
        Cabinet a(0, tmp.path());
        QTRY_VERIFY(a.ready);
        QCOMPARE(restarted.sites[0].tracking[20], QString("TEST-901"));
        QVERIFY(restarted.sites[0].tracking[2].isEmpty());
    }
    void capacityAndReplay() {
        QTemporaryDir tmp;
        Controller c;
        QVERIFY(c.start(tmp.filePath("capacity.db")));
        Cabinet a(0, tmp.path());
        QTRY_VERIFY(a.ready);
        for (int box : {20, 22, 23}) {
            QString tracking = "FULL-" + QString::number(box);
            a.submit("deposit", {{"tracking", tracking}, {"size", 2}});
            QTRY_COMPARE(c.sites[0].active, box);
            a.moveItem();
            a.closeDoor();
            QTRY_COMPARE(c.sites[0].tracking[box], tracking);
        }
        a.submit("deposit", {{"tracking", "FULL-24"}, {"size", 2}});
        QTRY_VERIFY(a.info.contains("空格"));
        QString req = uid();
        Json data{{"size", 1}, {"tracking", "BOX-001"}};
        a.peer.send("deposit", data, req);
        QTRY_COMPARE(c.sites[0].active, 12);
        a.closeDoor();
        QTRY_COMPARE(c.sites[0].active, -1);
        a.peer.send("deposit", data, req);
        QTRY_VERIFY(a.info.contains("重复"));
        QVERIFY(c.sites[0].tracking[12].isEmpty());
    }
    void realDeadline() {
        QTemporaryDir tmp;
        Controller c;
        QVERIFY(c.start(tmp.filePath("timer.db")));
        Cabinet a(0, tmp.path());
        QTRY_VERIFY(a.ready);
        a.submit("pickup", {{"code", "582314"}});
        QTRY_COMPARE(c.sites[0].active, 2);
        QElapsedTimer elapsed;
        elapsed.start();
        QTRY_VERIFY_WITH_TIMEOUT(c.sites[0].active == -1, 18000);
        QVERIFY(elapsed.elapsed() >= 14500);
        QVERIFY(!c.sites[0].tracking[2].isEmpty());
        QVERIFY(a.timed);
    }
    void heartbeatLoss() {
        QTemporaryDir tmp;
        Controller c;
        QVERIFY(c.start(tmp.filePath("pulse.db")));
        Cabinet a(1, tmp.path());
        QTRY_VERIFY(a.ready);
        a.peer.heartbeat = false;
        QTRY_VERIFY_WITH_TIMEOUT(
            c.store.one("SELECT 1 FROM alarm WHERE site=1 AND kind='柜机离线'").isValid(), 12000);
        a.peer.heartbeat = true;
        QTRY_VERIFY(a.ready && c.sites[1].ready);
        QTRY_VERIFY(
            c.store.one("SELECT 1 FROM alarm WHERE site=1 AND kind='柜机离线' AND cleared IS NOT NULL")
                .isValid());
    }
    void guiWorkflow() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        qputenv("LOCKER_DATA_DIR", tmp.path().toUtf8());
        UiKit::theme(*qApp);
        Controller c;
        QVERIFY(c.start(tmp.filePath("sample.db")));
        QString out = qEnvironmentVariable("LOCKER_SHOTS");
        QFile log(out + "/protocol.jsonl");
        if (!out.isEmpty()) {
            QDir().mkpath(out);
            QVERIFY(log.open(QIODevice::WriteOnly | QIODevice::Truncate));
            connect(&c.hub, &Hub::trace, &log, [&](int, QString dir, QString frame) {
                auto obj = QJsonDocument::fromJson(frame.toUtf8()).object();
                if (obj.isEmpty())
                    return;
                obj["direction"] = dir;
                log.write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n");
            });
        }
        Dashboard w(&c);
        Terminal sim;
        w.show();
        sim.show();
        auto tabs = w.findChild<QTabWidget *>();
        auto modes = sim.findChild<QTabWidget *>();
        QVERIFY(tabs && modes);
        QTRY_VERIFY(c.sites[0].ready && c.sites[1].ready && c.sites[2].ready);
        auto shot = [](QWidget &win, QString name) {
            QTest::qWait(180);
            QString dir = qEnvironmentVariable("LOCKER_SHOTS");
            if (!dir.isEmpty()) {
                QDir().mkpath(dir);
                QVERIFY(win.grab().save(dir + "/" + name + ".png"));
            }
        };
        auto click = [&](QString text) {
            for (auto b : sim.findChildren<QPushButton *>())
                if (b->text() == text && b->isEnabled()) {
                    b->click();
                    return true;
                }
            return false;
        };
        shot(w, "01-overview");
        shot(sim, "02-terminal");
        auto pin = sim.findChild<QLineEdit *>("pin");
        QVERIFY(pin);
        pin->setText("582314");
        QVERIFY(click("验证并开门"));
        QTRY_COMPARE(c.sites[0].active, 2);
        shot(sim, "03-unlocked");
        QVERIFY(click("取出包裹"));
        QVERIFY(click("关闭柜门"));
        QTRY_VERIFY(c.sites[0].tracking[2].isEmpty());
        modes->setCurrentIndex(1);
        shot(sim, "04-courier");
        for (auto e : sim.findChildren<QLineEdit *>())
            if (e->placeholderText().contains("运单号"))
                e->setText("QT-20261227");
        QTimer::singleShot(100, [] {
            auto d = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!d)
                return;
            for (auto edit : d->findChildren<QLineEdit *>())
                if (edit->echoMode() == QLineEdit::Password)
                    edit->setText("courier123");
            d->findChild<QPushButton *>()->click();
        });
        QVERIFY(click("快递员登录并投件"));
        QTRY_COMPARE(c.sites[0].active, 1);
        QVERIFY(click("放入包裹"));
        QVERIFY(click("关闭柜门"));
        QTRY_COMPARE(c.sites[0].tracking[1], QString("QT-20261227"));
        shot(sim, "05-deposit");
        modes->setCurrentIndex(2);
        QVERIFY(click("发送非法报文"));
        QVERIFY(click("模拟掉线"));
        QTRY_VERIFY(!c.sites[0].ready);
        shot(sim, "06-fault");
        tabs->setCurrentIndex(2);
        shot(w, "07-alert");
        QVERIFY(click("恢复连接"));
        QTRY_VERIFY(c.sites[0].ready);
        for (int n : {1, 3, 4, 5}) {
            tabs->setCurrentIndex(n);
            shot(w, QString("08-tab%1").arg(n));
        }
        QVERIFY(c.store.error.isEmpty());
    }
    void network() {
        Hub hub;
        QVERIFY(hub.start());
        int pulses = 0;
        QString log;
        connect(&hub, &Hub::trace, this, [&](int, QString, QString msg) {
            if (msg.contains("heartbeat"))
                ++pulses;
            log += msg;
        });
        Peer a(0, nullptr), b(1, nullptr), c(2, nullptr);
        QTRY_VERIFY(a.online && b.online && c.online);
        QTRY_VERIFY(pulses >= 3);
        a.send("check", {{"code", "987612"}});
        QTRY_VERIFY(log.contains("******"));
        QVERIFY(!log.contains("987612"));
        b.enable(false);
        QTRY_VERIFY(!hub.online(1));
        QVERIFY(hub.online(0) && hub.online(2));
        b.enable(true);
        QTRY_VERIFY(b.online);
        QVERIFY(hub.online(1));
    }
};
QTEST_MAIN(Tests)
#include "tests.moc"
