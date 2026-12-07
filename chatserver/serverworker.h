#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QJsonObject>
#include <QString>

class QTcpSocket;

// 一个客户端连接对应一个 ServerWorker。
// 它负责从这个 socket 收数据、把 JSON 对象拆出来交给服务器，
// 以及把服务器要广播的内容写回去。
class ServerWorker : public QObject
{
    Q_OBJECT

public:
    explicit ServerWorker(QObject *parent = nullptr);
    ~ServerWorker() override;

    bool setSocketDescriptor(qintptr socketDescriptor);

    void sendJson(const QJsonObject &json);

    QString userName() const { return m_userName; }
    void setUserName(const QString &name) { m_userName = name; }
    bool isLoggedIn() const { return !m_userName.isEmpty(); }

    QString peerAddress() const;

signals:
    void logMessage(const QString &text);
    void jsonReceived(ServerWorker *sender, const QJsonObject &json);
    void disconnected(ServerWorker *sender);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    void processBuffer();

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_userName;
};

#endif // SERVERWORKER_H
