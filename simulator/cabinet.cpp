#include <QFile>
#include "cabinet.h"
#include <QSaveFile>
#include <QJsonDocument>

Cabinet::Cabinet(int d, QString directory, QObject *parent)
    : QObject(parent), peer(d, this), file(directory + "/cabinet-" + QString::number(d) + ".json") {
    timer.setSingleShot(true);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, [this] { closeDoor(true); });
    connect(&peer, &Peer::status, this, [this](bool on) {
        ready = false;
        info = on ? "正在同步" : "连接断开";
        emit changed();
    });
    connect(&peer, &Peer::message, this, &Cabinet::receive);
}
Json Cabinet::state() const {
    return {{"instance", instanceId}, {"items", items}, {"active", active}, {"mode", mode}, {"jam", jam},
            {"lastReq", lastReq},     {"timed", timed}};
}
bool Cabinet::save() {
    QSaveFile out(file);
    auto bytes = QJsonDocument(state()).toJson(QJsonDocument::Compact);
    return out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() && out.commit();
}
void Cabinet::load(QString instance, QString seed) {
    if (instanceId == instance)
        return;
    timer.stop();
    instanceId = instance;
    items = seed;
    active = -1;
    jam = timed = false;
    lastReq.clear();
    mode.clear();
    QFile f(file);
    if (f.open(QIODevice::ReadOnly)) {
        auto obj = QJsonDocument::fromJson(f.readAll()).object();
        if (obj["instance"].toString() == instance) {
            items = obj["items"].toString();
            active = obj["active"].toInt(-1);
            mode = obj["mode"].toString();
            jam = obj["jam"].toBool();
            timed = obj["timed"].toBool();
            lastReq = obj["lastReq"].toString();
            if (active >= 0 && active < 24 && !jam)
                timer.start(15000);
        }
    }
}
void Cabinet::receive(QString type, Json data, QString req) {
    if (type == "sync") {
        load(data["instance"].toString(), data["items"].toString());
        report();
        return;
    }
    if (type == "ready") {
        ready = true;
        info = "柜机已同步，可以办理业务";
    }
    if (type == "result") {
        info = data["text"].toString();
        if (!data["code"].toString().isEmpty())
            notice = info + "　取件码  " + data["code"].toString();
    }
    if (type == "snapshotRequest") {
        report();
        return;
    }
    if (type == "open") {
        int k = data["box"].toInt(-1);
        if (!ready || active >= 0 || k < 0 || k >= 24 || req.isEmpty() || req == lastReq) {
            report();
            return;
        }
        if (dropNext) {
            dropNext = false;
            info = "模拟丢失本次开柜命令，等待管理端核对";
            emit changed();
            return;
        }
        active = k;
        lastReq = req;
        mode = data["mode"].toString();
        timed = false;
        info = boxId(peer.id, k) + " 已开门，请操作包裹后关门";
        peer.send("ack", {{"box", k}}, req);
        timer.start(15000);
        report();
        return;
    }
    emit changed();
}
void Cabinet::submit(QString type, Json data) {
    if (!ready || active >= 0)
        return;
    info = "等待管理端验证…";
    peer.send(type, data, uid());
    emit changed();
}
void Cabinet::report() {
    if (!save()) {
        ready = false;
        info = "快照写入失败，请检查目录权限";
        peer.enable(false);
    } else
        peer.send("snapshot", state(), lastReq);
    emit changed();
}
void Cabinet::moveItem() {
    if (active < 0 || active >= items.size() || jam)
        return;
    items[active] = items[active] == '1' ? '0' : '1';
    info = items[active] == '1' ? "已检测到包裹，请关门" : "包裹已取出，请关门";
    report();
}
void Cabinet::closeDoor(bool timeout) {
    if (active < 0)
        return;
    timer.stop();
    timed = timeout;
    if (blockNext) {
        blockNext = false;
        jam = true;
        info = "模拟卡门，请排障后再次关门";
    } else {
        jam = false;
        active = -1;
        info = timeout ? "已超时关门" : "柜门已关闭";
    }
    report();
}
int Cabinet::remaining() const {
    return qMax(0, (timer.remainingTime() + 999) / 1000);
}
