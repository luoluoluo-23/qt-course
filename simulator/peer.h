#pragma once
#include "wire.h"
class Peer : public QObject {
    Q_OBJECT
  public:
    Peer(int device, QObject *parent);
    ~Peer() override {
        socket.disconnect(this);
        socket.abort();
    }
    void enable(bool on);
    void send(QString type, Json body = {}, QString req = {});
    int id;
    bool enabled = true, online = false, heartbeat = true;
    QTcpSocket socket;
  signals:
    void status(bool connected);
    void message(QString type, Json body, QString req);

  private:
    void dial();
    Wire *wire = nullptr;
};
