#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QThreadPool>
#include <QVector>
#include <QStringList>

class ServerWorker;

// 聊天服务器：只管接受连接、分发消息、维护在线名单，
// 每个连接交给线程池里的一个 ServerWorker（QRunnable）去收发。
class ChatServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);

    void stopServer();
    QStringList userNames() const;

signals:
    void logMessage(const QString &text);
    void userListChanged(const QStringList &users);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onJsonReceived(ServerWorker *sender, const QJsonObject &json);
    void onWorkerDisconnected(ServerWorker *sender);

private:
    void broadcast(const QJsonObject &json, ServerWorker *except = nullptr);
    void broadcastUserList();
    void handleLogin(ServerWorker *sender, const QJsonObject &json);
    void handleMessage(ServerWorker *sender, const QJsonObject &json);
    void handlePrivate(ServerWorker *sender, const QJsonObject &json);
    void handleLogout(ServerWorker *sender);

    QThreadPool m_pool;                 // 每个客户端占一个池线程
    QVector<ServerWorker *> m_clients;
};

#endif // CHATSERVER_H
