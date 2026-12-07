#include "serverworker.h"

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

    // 一条 JSON 占一行，接收端按行切分
    QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket->write(data);
}

void ServerWorker::onReadyRead()
{
    if (m_socket == nullptr)
        return;

    m_buffer.append(m_socket->readAll());
    processBuffer();
}

// 处理粘包：缓冲区里可能一次收到多条、也可能只收到半条
void ServerWorker::processBuffer()
{
    int newline = m_buffer.indexOf('\n');
    while (newline >= 0) {
        const QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (!line.trimmed().isEmpty()) {
            QJsonParseError error;
            const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
            if (error.error == QJsonParseError::NoError && doc.isObject())
                emit jsonReceived(this, doc.object());
            else
                emit logMessage(QString("收到无法解析的数据：%1").arg(QString::fromUtf8(line)));
        }
        newline = m_buffer.indexOf('\n');
    }
}

void ServerWorker::onDisconnected()
{
    emit disconnected(this);
}
