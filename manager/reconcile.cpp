#include "controller.h"
#include <QRegularExpression>

// A snapshot is the physical truth. Only the outstanding box may differ from
// the ledger. Resolve it atomically when the door has actually closed.
void Controller::snapshot(int i, Json data) {
    QString bits = data["items"].toString(), last = data["lastReq"].toString();
    int active = data["active"].toInt(-2);
    bool jam = data["jam"].toBool();
    if (data["instance"].toString() != instance ||
        !QRegularExpression("^[01]{24}$").match(bits).hasMatch() || active < -1 || active >= 24 ||
        !data["jam"].isBool() || (jam && active < 0)) {
        fail(i, "无效快照，已暂停控制");
        return;
    }
    auto &s = sites[i];
    bool sync = !s.ready;
    auto pending = store.query("SELECT box,operation,tracking,req FROM pending WHERE site=?", {i});
    int k = -1;
    QString mode, tracking, req;
    if (pending.next()) {
        k = pending.value(0).toInt();
        mode = pending.value(1).toString();
        tracking = pending.value(2).toString();
        req = pending.value(3).toString();
    }
    pending.finish();
    bool matched = k >= 0 && last == req;
    if (active >= 0 && (!matched || active != k)) {
        fail(i, "开门记录与请求不一致");
        return;
    }
    for (int j = 0; j < 24; j++) {
        if (j == k && matched)
            continue;
        if ((bits[j] == '1') != (!s.tracking[j].isEmpty())) {
            fail(i, boxId(i, j) + " 有件状态与订单不一致");
            return;
        }
    }
    if (!store.begin()) {
        fail(i, store.error);
        return;
    }
    QString text, pin;
    if (sync) {
        store.alarm(i, -1, "柜机离线", false);
        store.alarm(i, -1, "状态待核对", false);
    }
    if (k >= 0) {
        store.alarm(i, k, "命令超时", false);
        store.alarm(i, k, "柜门卡住", jam);
        if (active < 0) {
            bool item = bits[k] == '1';
            if (!matched)
                text = "指令未执行，已取消预留";
            else if (mode == "deposit") {
                if (item) {
                    pin = store.code();
                    store.query("INSERT INTO parcel VALUES(?,?,?,?,?,NULL)",
                                {tracking, i, k, pin, nowText()});
                    text = "投件成功 · " + tracking;
                } else
                    text = "未放入包裹，已取消投件";
            } else if (!s.tracking[k].isEmpty()) {
                if (item)
                    text = "包裹仍在柜内，原取件码有效";
                else {
                    store.query("UPDATE parcel SET taken=? WHERE site=? AND box=? AND taken IS NULL",
                                {nowText(), i, k});
                    store.alarm(i, k, "包裹滞留", false);
                    text = "取件完成，原码已失效";
                }
            } else
                text = "远程检查完成";
            if (matched && data["timed"].toBool())
                text.prepend("超时关门 · ");
            store.audit(i, k, "系统", text, req);
            store.query("DELETE FROM pending WHERE site=?", {i});
        } else if (jam && !s.jam)
            store.audit(i, k, "设备", "关门失败，已告警", req);
        else if (s.active != k)
            store.audit(i, k, "设备", "门磁确认打开", req);
    }
    if (!store.finish()) {
        fail(i, store.error);
        return;
    }
    awaiting[i].clear();
    s.ready = true;
    s.active = active;
    s.items = bits;
    s.jam = jam;
    s.lastReport = nowText();
    if (active < 0)
        load(i);
    if (sync)
        hub.send(i, "ready");
    if (!text.isEmpty())
        result(i, boxId(i, k) + " · " + text, pin);
    emit changed();
}
