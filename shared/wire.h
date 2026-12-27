#pragma once
#include <QObject>
#include <QJsonObject>
#include <QTcpSocket>
#include <QDateTime>
using Json = QJsonObject;
QString uid();
QString station(int i);
QString boxId(int i, int k);
int sizeOfSlot(int k);
QString sizeText(int size);
QString dataRoot();
quint16 serverPort();

// One decoder per socket. Frames are delimited by LF.
class Wire : public QObject {
    Q_OBJECT
  public:
    Wire(QTcpSocket *s, int device, QObject *parent);
    void send(const QString &type, const Json &payload = {}, const QString &request = {});
    void feed(const QByteArray &bytes);
    int device() const { return id; }
    QTcpSocket *socket;
  signals:
    void received(QString type, Json payload, QString request);
    void invalid(QString reason);
    void trace(QString direction, Json frame);

  private:
    QByteArray buffer;
    int id, sent = 0, last = 0;
    QString session, peer;
};
