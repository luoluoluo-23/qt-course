#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QAbstractSocket>
#include <QJsonObject>
#include <QString>

class QTcpSocket;

// 客户端的通讯部分：负责连接服务器、收发 JSON，
// 界面只跟这个类打交道，不直接碰 socket。
class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    void sendJson(const QJsonObject &json);
    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void jsonReceived(const QJsonObject &json);
    void errorMessage(const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void processBuffer();

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
};

#endif // CHATCLIENT_H
