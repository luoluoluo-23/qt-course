#pragma once
#include "hub.h"
#include "store.h"

struct Site {
    bool ready = false, jam = false;
    int active = -1;
    QString items = QString(24, '0'), lastReport;
    QString tracking[24], stored[24];
    bool late[24] = {};
};
class Controller : public QObject {
    Q_OBJECT
  public:
    Controller(QObject *parent = nullptr);
    bool start(QString file);
    QString remote(int i, int k, QString reason);
    Store store;
    Hub hub;
    Site sites[3];
    QString error;
  signals:
    void changed();
    void feedback(QString text);

  private:
    void load(int i);
    void link(int i, bool connected);
    void receive(int i, QString type, Json data, QString req);
    QString order(int i, QString type, Json data, QString req);
    void snapshot(int i, Json data);
    void result(int i, QString text, QString pin = {});
    void fail(int i, QString reason);
    QString instance;
    QString awaiting[3];
};
