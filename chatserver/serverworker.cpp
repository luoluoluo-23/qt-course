#include "serverworker.h"

#include <QDataStream>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>
#include <QTcpSocket>

ServerWorker::ServerWorker(qintptr socketDescriptor, QObject *parent)
    : QObject(parent)
    , m_descriptor(socketDescriptor)
{
    // 由我们自己 deleteLater()，不让线程池回收，否则 QObject 那部分会漏
    setAutoDelete(false);
}

ServerWorker::~ServerWorker()
{
}

// ---------------- 跨线程安全的几个访问器 ----------------

QString ServerWorker::userName() const
{
    QMutexLocker locker(&m_mutex);
    return m_userName;
}

void ServerWorker::setUserName(const QString &name)
{
    QMutexLocker locker(&m_mutex);
    m_userName = name;
}

bool ServerWorker::isLoggedIn() const
{
    QMutexLocker locker(&m_mutex);
    return !m_userName.isEmpty();
}

QString ServerWorker::peerAddress() const
{
    QMutexLocker locker(&m_mutex);
    return m_peer;
}

void ServerWorker::sendJson(const QJsonObject &json)
{
    QMutexLocker locker(&m_mutex);
    if (m_stop)
        return;
    m_pending.append(QJsonDocument(json).toJson(QJsonDocument::Compact));
}

void ServerWorker::requestStop()
{
    QMutexLocker locker(&m_mutex);
    m_stop = true;
}

bool ServerWorker::shouldStop()
{
    QMutexLocker locker(&m_mutex);
    return m_stop;
}

// ---------------- 线程里跑的收发循环 ----------------

void ServerWorker::flushPending(QTcpSocket *socket)
{
    QList<QByteArray> outgoing;
    QString name;
    {
        QMutexLocker locker(&m_mutex);
        outgoing.swap(m_pending);
        name = m_userName;
    }

    for (const QByteArray &data : outgoing) {
        QDataStream stream(socket);
        stream.setVersion(QDataStream::Qt_5_12);
        stream << data;
        emit logMessage(QString("Sent to %1: %2")
                        .arg(name.isEmpty() ? peerAddress() : name,
                             QString::fromUtf8(data)));
    }
}

void ServerWorker::run()
{
    QTcpSocket socket;
    if (!socket.setSocketDescriptor(m_descriptor)) {
        emit logMessage("有客户端连接进来，但接管 socket 失败");
        emit closed(this);
        return;
    }

    {
        QMutexLocker locker(&m_mutex);
        m_peer = QString("%1:%2")
                .arg(socket.peerAddress().toString())
                .arg(socket.peerPort());
    }

    emit logMessage(QString("客户端 %1 已连接").arg(peerAddress()));

    QByteArray buffer;
    bool connected = true;

    while (connected && !shouldStop()) {
        // 1) 把服务器排队的消息写出去
        flushPending(&socket);

        // 2) 收数据：没有可读的就等一小会儿，这样关闭服务器时能及时退出循环
        if (socket.bytesAvailable() == 0 && !socket.waitForReadyRead(50)) {
            if (socket.state() != QAbstractSocket::ConnectedState)
                break;
            continue;
        }

        buffer.append(socket.readAll());

        // 3) 拆包：QDataStream 写 QByteArray 的格式是 4 字节长度 + 数据，
        //    收全一条就从 buffer 里删掉，避免重复解析旧数据
        while (buffer.size() >= 4) {
            quint32 length = 0;
            {
                QDataStream header(buffer.left(4));
                header.setVersion(QDataStream::Qt_5_12);
                header >> length;
            }
            if (length == 0xffffffffu)
                length = 0;
            if (length > 16u * 1024u * 1024u) {
                emit logMessage("收到异常长度的数据，连接断开");
                connected = false;
                break;
            }
            if (static_cast<quint32>(buffer.size()) < 4u + length)
                break;  // 还没收全，等下一次读

            const QByteArray data = buffer.mid(4, static_cast<int>(length));
            buffer.remove(0, 4 + static_cast<int>(length));

            QString name = userName();
            emit logMessage(QString("Received from %1: %2")
                            .arg(name.isEmpty() ? peerAddress() : name,
                                 QString::fromUtf8(data)));

            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
            if (error.error == QJsonParseError::NoError && doc.isObject())
                emit jsonReceived(this, doc.object());
            else
                emit logMessage(QString("收到无法解析的数据：%1").arg(QString::fromUtf8(data)));
        }

        if (socket.state() != QAbstractSocket::ConnectedState)
            connected = false;
    }

    // 退出前把剩下的消息尽力写出去（比如「服务器已关闭」）
    flushPending(&socket);
    socket.flush();
    socket.disconnectFromHost();

    emit closed(this);
}
