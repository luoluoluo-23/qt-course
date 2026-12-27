#include "controller.h"
#include <QTimer>
#include <QRegularExpression>
Controller::Controller(QObject *parent) : QObject(parent) {
    connect(&hub, &Hub::status, this, &Controller::link);
    connect(&hub, &Hub::message, this, &Controller::receive);
}
bool Controller::start(QString file) {
    if (!store.open(file)) {
        error = store.error;
        return false;
    }
    instance = store.one("SELECT value FROM meta WHERE key='instance'").toString();
    for (int i = 0; i < 3; i++)
        load(i);
    if (!hub.start()) {
        error = "监听失败，请检查是否已有管理端运行";
        return false;
    }
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        store.overdue();
        for (int i = 0; i < 3; ++i)
            load(i);
        emit changed();
    });
    timer->start(30000);
    return true;
}
void Controller::load(int i) {
    auto &s = sites[i];
    for (int k = 0; k < 24; ++k) {
        s.tracking[k].clear();
        s.stored[k].clear();
        s.late[k] = false;
    }
    auto q = store.query("SELECT box,tracking,stored FROM parcel WHERE site=? AND taken IS NULL", {i});
    while (q.next()) {
        int k = q.value(0).toInt();
        if (k < 0 || k >= 24)
            continue;
        s.tracking[k] = q.value(1).toString();
        s.stored[k] = q.value(2).toString();
        s.late[k] = QDateTime::fromString(s.stored[k], "yyyy-MM-dd HH:mm:ss")
                        .secsTo(QDateTime::currentDateTime()) >= 86400;
    }
}
void Controller::link(int i, bool connected) {
    auto &s = sites[i];
    s.ready = false;
    awaiting[i].clear();
    if (connected) {
        QString bits(24, '0');
        for (int k = 0; k < 24; ++k)
            if (!s.tracking[k].isEmpty())
                bits[k] = '1';
        hub.send(i, "sync", {{"instance", instance}, {"items", bits}});
    } else
        store.alarm(i, -1, "柜机离线", true);
    store.audit(i, -1, "设备", connected ? "注册" : "断开连接");
    emit changed();
}
void Controller::fail(int i, QString reason) {
    sites[i].ready = false;
    store.alarm(i, -1, "状态待核对", true);
    store.audit(i, -1, "系统", "同步失败", reason);
    result(i, reason);
    emit changed();
}
void Controller::result(int i, QString text, QString pin) {
    hub.send(i, "result", {{"text", text}, {"code", pin}});
    emit feedback(station(i) + " · " + text);
}
void Controller::receive(int i, QString type, Json data, QString req) {
    if (type == "snapshot") {
        snapshot(i, data);
        return;
    }
    if (type == "ack") {
        if (!req.isEmpty() && req == awaiting[i]) {
            store.audit(i, data["box"].toInt(-1), "设备", "开门应答", req);
            emit changed();
        }
        return; // The ACK alone never completes a transaction.
    }
    if (type != "deposit" && type != "pickup") {
        result(i, "不支持的消息类型");
        return;
    }
    auto why = order(i, type, data, req);
    if (!why.isEmpty()) {
        store.audit(i, -1, type == "deposit" ? "快递员" : "收件人", "拒绝请求", why);
        result(i, why);
        emit changed();
    }
}
QString Controller::remote(int i, int k, QString reason) {
    if (reason.trimmed().isEmpty())
        return "请填写开门原因";
    return order(i, "remote", {{"box", k}, {"reason", reason.trimmed()}}, uid());
}
QString Controller::order(int i, QString type, Json data, QString req) {
    auto &s = sites[i];
    if (!s.ready || !hub.online(i))
        return "柜机未同步，暂不可用";
    if (s.active >= 0 || store.one("SELECT 1 FROM pending WHERE site=?", {i}).isValid())
        return "请先结束当前操作";
    if (req.isEmpty() || req.size() > 64 ||
        store.one("SELECT 1 FROM requests WHERE req=?", {req}).isValid())
        return "重复或无效请求";
    int k = -1;
    QString tracking, actor, action;
    if (type == "deposit") {
        actor = "快递员";
        action = "申请投件";
        tracking = data["tracking"].toString().trimmed().toUpper();
        int size = data["size"].toInt(-1);
        if (!QRegularExpression("^[A-Z0-9-]{3,30}$").match(tracking).hasMatch() || size < 0 || size > 2)
            return "请输入 3–30 位字母、数字或短横线及正确尺寸";
        if (store
                .one("SELECT 1 FROM parcel WHERE tracking=? UNION SELECT 1 FROM pending WHERE tracking=?",
                     {tracking, tracking})
                .isValid())
            return "此运单号已使用";
        for (int j = 0; j < 24; ++j)
            if (sizeOfSlot(j) >= size && s.tracking[j].isEmpty() && s.items[j] == '0') {
                k = j;
                break;
            }
        if (k < 0)
            return "没有合适的空格，请更换站点";
    } else if (type == "pickup") {
        actor = "收件人";
        action = "验证通过";
        QString pin = data["code"].toString();
        auto box = store.one("SELECT box FROM parcel WHERE site=? AND code=? AND taken IS NULL", {i, pin});
        if (!box.isValid())
            return "取件码无效、已使用或不属于当前柜机";
        k = box.toInt();
    } else {
        k = data["box"].toInt(-1);
        actor = "管理员";
        action = "远程开门";
    }
    if (k < 0 || k >= 24)
        return "无效格口";
    if (!store.begin())
        return store.error;
    store.query("INSERT INTO requests VALUES(?,?)", {req, nowText()});
    store.query("INSERT INTO pending VALUES(?,?,?,?,?,?)", {i, k, type, tracking, req, nowText()});
    store.audit(i, k, actor, action, data["reason"].toString() + " " + tracking + " " + req);
    if (!store.finish())
        return "无法保存请求，请重试";
    awaiting[i] = req;
    hub.send(i, "open", {{"box", k}, {"mode", type}}, req);
    emit changed();
    QTimer::singleShot(3000, this, [this, i, k, req] {
        if (awaiting[i] != req || !hub.online(i))
            return;
        sites[i].ready = false;
        store.alarm(i, k, "命令超时", true);
        store.audit(i, k, "系统", "开门超时，查询快照", req);
        hub.send(i, "snapshotRequest", {}, req);
        emit changed();
    });
    return {};
}
