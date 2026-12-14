#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QJsonObject>
#include <QMutex>
#include <QObject>
#include <QRunnable>
#include <QString>
#include <QStringList>

class QTcpSocket;

// 一个客户端连接对应一个 ServerWorker。
// 它同时是一个 QRunnable：交给 QThreadPool 之后，run() 在自己的线程里
// 用阻塞方式读写这个 socket，服务器主线程只通过信号/队列跟它打交道。
class ServerWorker : public QObject, public QRunnable
{
    Q_OBJECT

public:
    explicit ServerWorker(qintptr socketDescriptor, QObject *parent = nullptr);
    ~ServerWorker() override;

    // QThreadPool 会在线程里调到这里，循环一直跑到连接断开
    void run() override;

    // 线程安全：把一条 JSON 放进发送队列，由这个 worker 自己的线程写出去
    void sendJson(const QJsonObject &json);

    // 主动请求结束（服务器关闭时用）
    void requestStop();

    QString userName() const;
    void setUserName(const QString &name);
    bool isLoggedIn() const;

    QString peerAddress() const;

signals:
    void logMessage(const QString &text);
    void jsonReceived(ServerWorker *sender, const QJsonObject &json);
    void closed(ServerWorker *sender);

private:
    bool shouldStop();
    void flushPending(QTcpSocket *socket);

    qintptr m_descriptor;
    mutable QMutex m_mutex;      // 保护下面这些成员（会被两个线程访问）
    QString m_userName;
    QString m_peer;
    QList<QByteArray> m_pending; // 待发送的 JSON 字节
    bool m_stop = false;
};

#endif // SERVERWORKER_H
