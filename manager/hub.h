#pragma once
#include "wire.h"
#include <QTcpServer>
#include <QElapsedTimer>

class Hub : public QObject {
    Q_OBJECT
  public:
    explicit Hub(QObject *parent = nullptr);
    ~Hub() override;
    bool start() { return server.listen(QHostAddress::LocalHost, serverPort()); }
    bool online(int i) const { return clients[i] != nullptr; }
    void send(int i, QString type, Json body = {}, QString req = {});
  signals:
    void status(int i, bool online);
    void message(int i, QString type, Json body, QString req);
    void trace(int i, QString direction, QString detail);

  private:
    void accept();
    QTcpServer server;
    Wire *clients[3] = {};
    QElapsedTimer seen[3];
};
