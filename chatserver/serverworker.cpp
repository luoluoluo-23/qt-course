#include "serverworker.h"

#include <QDataStream>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>

ServerWorker::ServerWorker(QObject *parent)
    : QObject(parent)
{
}

ServerWorker::~ServerWorker()
{
}

// 把 QTcpServer 拿到的描述符接管过来，之后这个 worker 就代表这条连接
bool ServerWorker::setSocketDescriptor(qintptr socketDescriptor)
{
    if (m_socket != nullptr)
        return false;

    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        delete m_socket;
        m_socket = nullptr;
        return false;
    }

    connect(m_socket, &QTcpSocket::readyRead, this, &ServerWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ServerWorker::onDisconnected);
    return true;
}

QString ServerWorker::peerAddress() const
{
    if (m_socket == nullptr)
        return QString();
    return QString("%1:%2")
            .arg(m_socket->peerAddress().toString())
            .arg(m_socket->peerPort());
}

void ServerWorker::sendJson(const QJsonObject &json)
{
    if (m_socket == nullptr || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    // 一条 JSON 序列化成一串字节，前面由 QDataStream 自动带上长度，
    // 接收端用事务的方式读，就不会出现粘包 / 半包的问题
    const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact);

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << data;

    emit logMessage(QString("Sent to %1: %2")
                    .arg(m_userName.isEmpty() ? peerAddress() : m_userName,
                         QString::fromUtf8(data)));
}

void ServerWorker::onReadyRead()
{
    if (m_socket == nullptr)
        return;

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);

    for (;;) {
        stream.startTransaction();
        QByteArray data;
        stream >> data;
        if (!stream.commitTransaction())
            break;  // 数据还没收全，等下一次 readyRead

        emit logMessage(QString("Received from %1: %2")
                        .arg(m_userName.isEmpty() ? peerAddress() : m_userName,
                             QString::fromUtf8(data)));

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if (error.error == QJsonParseError::NoError && doc.isObject())
            emit jsonReceived(this, doc.object());
        else
            emit logMessage(QString("收到无法解析的数据：%1").arg(QString::fromUtf8(data)));
    }
}

void ServerWorker::onDisconnected()
{
    emit disconnected(this);
}
