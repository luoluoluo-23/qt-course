#pragma once
#include "peer.h"
#include <QTimer>
#include <QElapsedTimer>

// Simulated physical state survives disconnects independently of the manager.
class Cabinet : public QObject {
    Q_OBJECT
  public:
    Cabinet(int device, QString directory, QObject *parent = nullptr);
    void submit(QString type, Json data);
    void moveItem();
    void closeDoor(bool timeout = false);
    void report();
    int remaining() const;
    Peer peer;
    int active = -1;
    QString items, mode, notice, info = "等待连接", lastReq;
    bool jam = false, blockNext = false, dropNext = false, ready = false, timed = false;
  signals:
    void changed();

  private:
    void receive(QString type, Json data, QString req);
    Json state() const;
    bool save();
    void load(QString instance, QString seed);
    QTimer timer;
    QString file, instanceId;
};
