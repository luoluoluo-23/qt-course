#include "hub.h"
#include <QJsonDocument>
#include <QTimer>
Hub::Hub(QObject *parent) : QObject(parent) {
    connect(&server, &QTcpServer::newConnection, this, &Hub::accept);
    auto timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        for (int i = 0; i < 3; i++)
            if (online(i) && seen[i].elapsed() > 9000)
                clients[i]->socket->abort();
    });
    timer->start(500);
}
Hub::~Hub() {
    // Prevent disconnection callbacks into already destroyed controller state.
    for (auto socket : server.findChildren<QTcpSocket *>()) {
        socket->disconnect(this);
        socket->abort();
    }
}
void Hub::send(int i, QString type, Json body, QString req) {
    if (online(i))
        clients[i]->send(type, body, req);
}
void Hub::accept() {
    while (server.hasPendingConnections()) {
        auto socket = server.nextPendingConnection();
        auto w = new Wire(socket, -1, socket);
        QTimer::singleShot(4000, w, [this, w] {
            if (w->device() < 0 || clients[w->device()] != w)
                w->socket->abort();
        });
        connect(w, &Wire::trace, this, [this, w](QString dir, Json msg) {
            // Keep codes out of the communication viewer and exported evidence.
            Json body = msg["payload"].toObject();
            for (QString key : {"code", "password"})
                if (body.contains(key))
                    body[key] = "******";
            msg["payload"] = body;
            emit trace(w->device(), dir,
                       QString::fromUtf8(QJsonDocument(msg).toJson(QJsonDocument::Compact)));
        });
        connect(w, &Wire::invalid, this, [this, w](QString err) { emit trace(w->device(), "拒绝", err); });
        connect(w, &Wire::received, this, [this, w](QString type, Json body, QString req) {
            int i = w->device();
            if (clients[i] != w) {
                if (type != "hello" || online(i)) {
                    w->socket->disconnectFromHost();
                    return;
                }
                clients[i] = w;
                seen[i].start();
                w->send("welcome");
                emit status(i, true);
                return;
            }
            seen[i].restart();
            if (type == "heartbeat")
                w->send("pong");
            else
                emit message(i, type, body, req);
        });
        connect(socket, &QTcpSocket::disconnected, this, [this, w] {
            int i = w->device();
            if (i >= 0 && clients[i] == w) {
                clients[i] = nullptr;
                emit status(i, false);
            }
            w->socket->deleteLater();
        });
    }
}
