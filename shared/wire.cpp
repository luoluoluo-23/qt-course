#include "wire.h"
#include <QJsonDocument>
#include <QStandardPaths>
#include <QUuid>
#include <QDir>
QString uid() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}
QString station(int i) {
    return QStringList{"东门驿站", "北区宿舍", "图书馆"}.value(i, "未注册");
}
QString boxId(int i, int k) {
    return QString("%1%2").arg(QChar('A' + i)).arg(k + 1, 2, 10, QChar('0'));
}
int sizeOfSlot(int k) {
    return k < 12 ? 0 : k < 20 ? 1 : 2;
}
QString sizeText(int n) {
    return QStringList{"小", "中", "大"}.value(n);
}
QString dataRoot() {
    QString dir = qEnvironmentVariable("LOCKER_DATA_DIR");
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/SmartLockerCourse";
    QDir().mkpath(dir);
    return dir;
}
quint16 serverPort() {
    int p = qEnvironmentVariableIntValue("LOCKER_PORT");
    return p > 0 && p < 65536 ? p : 42633;
}
Wire::Wire(QTcpSocket *s, int d, QObject *parent) : QObject(parent), socket(s), id(d), session(uid()) {
    connect(s, &QTcpSocket::readyRead, this, [this] { feed(socket->readAll()); });
}
void Wire::send(const QString &type, const Json &payload, const QString &request) {
    if (socket->state() != QTcpSocket::ConnectedState || id < 0)
        return;
    Json msg{{"deviceId", id},
             {"type", type},
             {"sessionId", session},
             {"seq", ++sent},
             {"timestamp", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
             {"requestId", request},
             {"payload", payload}};
    socket->write(QJsonDocument(msg).toJson(QJsonDocument::Compact) + '\n');
    emit trace("发送", msg);
}
void Wire::feed(const QByteArray &bytes) {
    buffer += bytes;
    int end;
    while ((end = buffer.indexOf('\n')) >= 0) {
        QByteArray raw = buffer.left(end);
        buffer.remove(0, end + 1);
        if (end > 65536) {
            emit invalid("报文超长");
            continue;
        }
        Json msg = QJsonDocument::fromJson(raw).object();
        int d = msg["deviceId"].toInt(-1), seq = msg["seq"].toInt(-1);
        QString sid = msg["sessionId"].toString(), type = msg["type"].toString();
        if (d < 0 || d >= 3 || (id >= 0 && d != id) || sid.isEmpty() || (!peer.isEmpty() && sid != peer) ||
            type.isEmpty() || !msg["payload"].isObject() || !msg["requestId"].isString() || seq < 1 ||
            !QDateTime::fromString(msg["timestamp"].toString(), Qt::ISODateWithMs).isValid()) {
            emit invalid("非法 JSON 或字段不完整");
            continue;
        }
        if (seq <= last) {
            emit invalid("重复或乱序报文");
            continue;
        }
        id = d;
        last = seq;
        peer = sid;
        emit trace("接收", msg);
        emit received(type, msg["payload"].toObject(), msg["requestId"].toString());
    }
    if (buffer.size() > 65536) {
        buffer.clear();
        emit invalid("长帧缺少分隔符");
        socket->abort();
    }
}
