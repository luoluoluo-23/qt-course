#include "store.h"
#include <QSqlError>
#include <QRandomGenerator>
#include <QDebug>
QString nowText() {
    return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
}
Store::Store() : db(QSqlDatabase::addDatabase("QSQLITE", uid())) {
}
Store::~Store() {
    QString key = db.connectionName();
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(key);
}
QSqlQuery Store::query(QString sql, QVariantList args) {
    QSqlQuery q(db);
    bool ok = q.prepare(sql);
    for (const auto &arg : args)
        q.addBindValue(arg);
    if (!ok || !q.exec()) {
        failed = true;
        error = q.lastError().text();
        qWarning() << sql << error;
    }
    return q;
}
QVariant Store::one(QString sql, QVariantList args) {
    auto q = query(sql, args);
    return q.next() ? q.value(0) : QVariant();
}
bool Store::begin() {
    failed = !db.transaction();
    if (failed)
        error = db.lastError().text();
    return !failed;
}
bool Store::finish() {
    if (!failed && db.commit())
        return true;
    if (!failed)
        error = db.lastError().text();
    db.rollback();
    return false;
}
bool Store::open(QString path) {
    db.setDatabaseName(path);
    if (!db.open()) {
        error = db.lastError().text();
        return false;
    }
    if (!begin())
        return false;
    query("CREATE TABLE IF NOT EXISTS parcel(tracking TEXT PRIMARY KEY,site INTEGER,box INTEGER,code "
          "TEXT,stored TEXT,taken TEXT)");
    query("CREATE UNIQUE INDEX IF NOT EXISTS occupied ON parcel(site,box) WHERE taken IS NULL");
    query("CREATE UNIQUE INDEX IF NOT EXISTS activeCode ON parcel(code) WHERE taken IS NULL");
    query("CREATE TABLE IF NOT EXISTS audit(time TEXT,site INTEGER,box INTEGER,actor TEXT,action "
          "TEXT,detail TEXT)");
    query("CREATE TABLE IF NOT EXISTS alarm(time TEXT,site INTEGER,box INTEGER,kind TEXT,ack TEXT,cleared "
          "TEXT)");
    query("CREATE UNIQUE INDEX IF NOT EXISTS alarmKey ON alarm(site,box,kind) WHERE cleared IS NULL");
    query("CREATE TABLE IF NOT EXISTS pending(site INTEGER PRIMARY KEY,box INTEGER,operation TEXT,tracking "
          "TEXT UNIQUE,req TEXT UNIQUE,started TEXT)");
    query("CREATE TABLE IF NOT EXISTS requests(req TEXT PRIMARY KEY,time TEXT)");
    query("CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY,value TEXT)");
    if (!one("SELECT value FROM meta WHERE key='instance'").isValid()) {
        query("INSERT INTO meta VALUES('instance',?)", {uid()});
        // Reproducible fictional parcels, including a 26-hour overdue case.
        // Completed, explicitly tagged demo history for the previous six days.
        // Each parcel uses a distinct time slot and is closed before the initial stock.
        for (int day = 6; day >= 1; --day) {
            const int total = 10 + (day * 7) % 13;
            for (int j = 0; j < total; ++j) {
                auto start = QDateTime(QDate::currentDate().addDays(-day), QTime(7, 0)).addSecs(1200 * j);
                auto end = start.addSecs(1200 + (j % 4) * 600);
                auto name = QString("DEMO-H%1-%2").arg(day).arg(j + 1);
                query("INSERT INTO parcel VALUES(?,?,?,NULL,?,?)",
                      {name, j % 3, QList<int>{1, 3, 4, 5, 6, 8, 9, 11}.at(j / 3),
                       start.toString("yyyy-MM-dd HH:mm:ss"), end.toString("yyyy-MM-dd HH:mm:ss")});
            }
        }
        for (int i = 0; i < 3; i++)
            for (int k : {0, 2, 7, 10, 13, 16, 21}) {
                QString tracking = "DEMO-" + boxId(i, k);
                QString pin = QString::number(582312 + i * 100 + k);
                int hours = k == 0 && i == 0 ? 26 : (k + 2 * i) % 17 + 1;
                query(
                    "INSERT INTO parcel VALUES(?,?,?,?,?,NULL)",
                    {tracking, i, k, pin,
                     QDateTime::currentDateTime().addSecs(-3600 * hours).toString("yyyy-MM-dd HH:mm:ss")});
            }
    }
    overdue();
    return finish();
}
QString Store::code() {
    for (;;) {
        QString pin = QString("%1").arg(QRandomGenerator::global()->bounded(1000000), 6, 10, QChar('0'));
        if (!one("SELECT 1 FROM parcel WHERE code=?", {pin}).isValid())
            return pin;
    }
}
void Store::audit(int i, int k, QString who, QString action, QString detail) {
    query("INSERT INTO audit VALUES(?,?,?,?,?,?)", {nowText(), i, k, who, action, detail});
}
void Store::alarm(int i, int k, QString kind, bool active) {
    if (active)
        query("INSERT OR IGNORE INTO alarm(time,site,box,kind) VALUES(?,?,?,?)", {nowText(), i, k, kind});
    else
        query("UPDATE alarm SET cleared=? WHERE site=? AND box=? AND kind=? AND cleared IS NULL",
              {nowText(), i, k, kind});
}
void Store::overdue() {
    const auto cutoff = QDateTime::currentDateTime().addSecs(-86400).toString("yyyy-MM-dd HH:mm:ss");
    query("INSERT OR IGNORE INTO alarm(time,site,box,kind) SELECT ?,site,box,'包裹滞留' FROM parcel WHERE "
          "taken IS NULL AND stored<=?",
          {nowText(), cutoff});
}
