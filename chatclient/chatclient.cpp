#include "chatclient.h"

#include <QDataStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
}

void ChatClient::connectToServer(const QString &host, quint16 port)
{
    if (m_socket != nullptr) {
        m_socket->abort();
        m_socket->deleteLater();
    }

    m_socket = new QTcpSocket(this);

    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ChatClient::onSocketError);

    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket == nullptr)
        return;
    m_socket->disconnectFromHost();
}

bool ChatClient::isConnected() const
{
    return m_socket != nullptr && m_socket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::sendJson(const QJsonObject &json)
{
    if (!isConnected())
        return;

    // 与服务器约定：JSON 紧凑序列化后用 QDataStream 写出去（自带长度）
    const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact);

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << data;
}

void ChatClient::onConnected()
{
    emit connected();
}

void ChatClient::onDisconnected()
{
    emit disconnected();
}

void ChatClient::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    const QString text = m_socket != nullptr ? m_socket->errorString() : QString("未知错误");
    emit errorMessage(text);
}

void ChatClient::onReadyRead()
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
            break;  // 数据还没收全

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if (error.error == QJsonParseError::NoError && doc.isObject())
            emit jsonReceived(doc.object());
        else
            emit errorMessage(QString("收到无法解析的数据：%1").arg(QString::fromUtf8(data)));
    }
}
