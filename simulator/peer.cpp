#include "peer.h"
#include <QHostAddress>
#include <QTimer>
Peer::Peer(int device, QObject *parent) : QObject(parent), id(device) {
    connect(&socket, &QTcpSocket::connected, this, [this] {
        wire = new Wire(&socket, id, this);
        connect(wire, &Wire::received, this, [this](QString type, Json body, QString req) {
            if (type == "welcome") {
                online = true;
                emit status(true);
            } else if (type != "pong")
                emit message(type, body, req);
        });
        wire->send("hello");
    });
    connect(&socket, &QTcpSocket::disconnected, this, [this] {
        if (wire) {
            wire->disconnect();
            wire->deleteLater();
            wire = nullptr;
        }
        online = false;
        emit status(false);
    });
    auto retry = new QTimer(this), pulse = new QTimer(this);
    connect(retry, &QTimer::timeout, this, &Peer::dial);
    retry->start(1500);
    connect(pulse, &QTimer::timeout, this, [this] {
        if (heartbeat)
            send("heartbeat");
    });
    pulse->start(3000);
    QTimer::singleShot(0, this, &Peer::dial);
}
void Peer::enable(bool on) {
    enabled = on;
    if (on)
        dial();
    else
        socket.abort();
}
void Peer::dial() {
    if (enabled && socket.state() == QTcpSocket::UnconnectedState)
        socket.connectToHost(QHostAddress::LocalHost, serverPort());
}
void Peer::send(QString type, Json body, QString req) {
    if (online && wire)
        wire->send(type, body, req);
}
