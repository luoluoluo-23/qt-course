#include "chatserver.h"
#include "serverworker.h"

#include <QJsonArray>
#include <QTime>
#include <QJsonObject>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
}

// 有新的客户端连上来时，QTcpServer 会调这里，参数是这条连接的描述符
void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker(this);
    if (!worker->setSocketDescriptor(socketDescriptor)) {
        worker->deleteLater();
        emit logMessage("有客户端连接进来，但接管 socket 失败");
        return;
    }

    connect(worker, &ServerWorker::logMessage, this, &ChatServer::logMessage);
    connect(worker, &ServerWorker::jsonReceived, this, &ChatServer::onJsonReceived);
    connect(worker, &ServerWorker::disconnected, this, &ChatServer::onWorkerDisconnected);

    m_clients.append(worker);
    emit logMessage(QString("客户端 %1 已连接（当前 %2 个连接）")
                    .arg(worker->peerAddress())
                    .arg(m_clients.size()));
}

void ChatServer::stopServer()
{
    // 先礼貌地告诉所有人服务器要关了，再断开
    QJsonObject bye;
    bye.insert("type", "system");
    bye.insert("text", "服务器已关闭");
    broadcast(bye);

    const auto clients = m_clients;
    m_clients.clear();
    for (ServerWorker *worker : clients) {
        worker->disconnect(this);
        worker->deleteLater();
    }

    close();
    emit logMessage("服务器已停止");
    emit userListChanged(QStringList());
}

QStringList ChatServer::userNames() const
{
    QStringList names;
    for (ServerWorker *worker : m_clients) {
        if (worker->isLoggedIn())
            names.append(worker->userName());
    }
    names.sort();
    return names;
}

void ChatServer::onJsonReceived(ServerWorker *sender, const QJsonObject &json)
{
    const QString type = json.value("type").toString();
    if (type == "login")
        handleLogin(sender, json);
    else if (type == "message")
        handleMessage(sender, json);
    else if (type == "logout")
        handleLogout(sender);
}

void ChatServer::handleLogin(ServerWorker *sender, const QJsonObject &json)
{
    const QString name = json.value("name").toString().trimmed();
    if (name.isEmpty()) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", "昵称不能为空");
        sender->sendJson(error);
        return;
    }

    for (ServerWorker *worker : m_clients) {
        if (worker != sender && worker->userName() == name) {
            QJsonObject error;
            error.insert("type", "system");
            error.insert("text", QString("昵称「%1」已经被占用了，换一个吧").arg(name));
            sender->sendJson(error);
            return;
        }
    }

    sender->setUserName(name);
    emit logMessage(QString("用户 %1 上线（%2）").arg(name, sender->peerAddress()));

    QJsonObject welcome;
    welcome.insert("type", "system");
    welcome.insert("text", QString("欢迎 %1 加入聊天室").arg(name));
    broadcast(welcome);

    broadcastUserList();
}

void ChatServer::handleMessage(ServerWorker *sender, const QJsonObject &json)
{
    if (!sender->isLoggedIn()) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", "请先登录再发言");
        sender->sendJson(error);
        return;
    }

    const QString text = json.value("text").toString();
    if (text.trimmed().isEmpty())
        return;

    QJsonObject message;
    message.insert("type", "message");
    message.insert("name", sender->userName());
    message.insert("text", text);
    message.insert("time", QTime::currentTime().toString("HH:mm:ss"));

    emit logMessage(QString("[广播] %1：%2").arg(sender->userName(), text));
    broadcast(message);
}

void ChatServer::handleLogout(ServerWorker *sender)
{
    if (!sender->isLoggedIn())
        return;

    const QString name = sender->userName();
    sender->setUserName(QString());
    emit logMessage(QString("用户 %1 退出了聊天室").arg(name));

    QJsonObject bye;
    bye.insert("type", "system");
    bye.insert("text", QString("%1 离开了聊天室").arg(name));
    broadcast(bye);

    broadcastUserList();
}

void ChatServer::onWorkerDisconnected(ServerWorker *sender)
{
    const bool wasLoggedIn = sender->isLoggedIn();
    const QString name = sender->userName();
    const QString address = sender->peerAddress();

    m_clients.removeAll(sender);
    sender->deleteLater();

    if (wasLoggedIn) {
        emit logMessage(QString("用户 %1 掉线了（%2）").arg(name, address));
        QJsonObject bye;
        bye.insert("type", "system");
        bye.insert("text", QString("%1 掉线了").arg(name));
        broadcast(bye);
    } else {
        emit logMessage(QString("客户端 %1 断开（未登录）").arg(address));
    }

    broadcastUserList();
}

void ChatServer::broadcast(const QJsonObject &json, ServerWorker *except)
{
    for (ServerWorker *worker : m_clients) {
        if (worker != except)
            worker->sendJson(json);
    }
}

void ChatServer::broadcastUserList()
{
    QJsonArray users;
    for (const QString &name : userNames())
        users.append(name);

    QJsonObject json;
    json.insert("type", "userList");
    json.insert("users", users);
    broadcast(json);

    emit userListChanged(userNames());
}
