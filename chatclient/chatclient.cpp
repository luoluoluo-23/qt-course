#include "chatclient.h"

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

    m_buffer.clear();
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

    // 与服务器约定：一条 JSON 占一行
    QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket->write(data);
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

    m_buffer.append(m_socket->readAll());
    processBuffer();
}

void ChatClient::processBuffer()
{
    int newline = m_buffer.indexOf('\n');
    while (newline >= 0) {
        const QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (!line.trimmed().isEmpty()) {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
            if (error.error == QJsonParseError::NoError && doc.isObject())
                emit jsonReceived(doc.object());
        }
        newline = m_buffer.indexOf('\n');
    }
}
