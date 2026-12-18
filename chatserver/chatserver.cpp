#include "chatserver.h"
#include "serverworker.h"

#include <QJsonArray>
#include <QThread>
#include <QTime>
#include <QJsonObject>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
    // 最多同时服务 8 个客户端线程，多出来的连接会在池里排队
    m_pool.setMaxThreadCount(qMax(4, QThread::idealThreadCount()));
}

// 有新的客户端连上来时，QTcpServer 会调这里，参数是这条连接的描述符
void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker(socketDescriptor, this);

    // 信号是跨线程发出来的，Qt 会自动排队到主线程执行
    connect(worker, &ServerWorker::logMessage, this, &ChatServer::logMessage);
    connect(worker, &ServerWorker::jsonReceived, this, &ChatServer::onJsonReceived);
    connect(worker, &ServerWorker::closed, this, &ChatServer::onWorkerDisconnected);

    m_clients.append(worker);
    m_pool.start(worker);   // 交给线程池，run() 里阻塞收发

    emit logMessage(QString("新的连接进来了，交给线程池处理（当前 %1 个连接）")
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
    for (ServerWorker *worker : clients)
        worker->requestStop();      // 让各线程的收发循环自己退出

    // 给线程一点时间把「服务器已关闭」写出去，然后回收
    if (!m_pool.waitForDone(3000))
        emit logMessage("还有线程没退出，强制继续关闭");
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
    else if (type == "private")
        handlePrivate(sender, json);
    else if (type == "logout")
        handleLogout(sender);
}

void ChatServer::handleLogin(ServerWorker *sender, const QJsonObject &json)
{
    // 视频里登录昵称是放在 text 字段里的，这里 username / name / text 都认
    QString name = json.value("text").toString().trimmed();
    if (name.isEmpty())
        name = json.value("username").toString().trimmed();
    if (name.isEmpty())
        name = json.value("name").toString().trimmed();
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

    // 通知所有人（包括自己）有新用户进来了，客户端收到 newuser 就往列表里加一行
    QJsonObject joined;
    joined.insert("type", "newuser");
    joined.insert("username", name);
    broadcast(joined);

    // 再把完整的在线名单推一遍，掉线重连、错过消息的客户端也能对齐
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
    message.insert("sender", sender->userName());
    message.insert("text", text);
    message.insert("time", QTime::currentTime().toString("HH:mm:ss"));

    emit logMessage(QString("[广播] %1：%2").arg(sender->userName(), text));
    broadcast(message, sender);  // 发送者自己已经在本机显示过了
}

void ChatServer::handlePrivate(ServerWorker *sender, const QJsonObject &json)
{
    if (!sender->isLoggedIn()) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", "请先登录再发言");
        sender->sendJson(error);
        return;
    }

    const QString to = json.value("to").toString().trimmed();
    const QString text = json.value("text").toString();
    if (text.trimmed().isEmpty())
        return;

    const QString from = sender->userName();
    if (to.isEmpty()) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", "请先选择私聊对象");
        sender->sendJson(error);
        return;
    }
    if (to == from) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", "不能给自己发私聊");
        sender->sendJson(error);
        return;
    }

    ServerWorker *target = nullptr;
    for (ServerWorker *worker : m_clients) {
        if (worker != sender && worker->userName() == to) {
            target = worker;
            break;
        }
    }
    if (!target) {
        QJsonObject error;
        error.insert("type", "system");
        error.insert("text", QString("用户「%1」不在线，私聊发送失败").arg(to));
        sender->sendJson(error);
        emit logMessage(QString("[私聊失败] %1 → %2：对方不在线").arg(from, to));
        return;
    }

    QJsonObject message;
    message.insert("type", "private");
    message.insert("sender", from);
    message.insert("to", to);
    message.insert("text", text);
    message.insert("time", QTime::currentTime().toString("HH:mm:ss"));

    emit logMessage(QString("[私聊] %1 → %2：%3").arg(from, to, text));
    target->sendJson(message);   // 只发给收信人
    sender->sendJson(message);   // 给发送者回一份，客户端据此显示「我 → 对方」
}

void ChatServer::handleLogout(ServerWorker *sender)
{
    if (!sender->isLoggedIn())
        return;

    const QString name = sender->userName();
    sender->setUserName(QString());
    emit logMessage(QString("用户 %1 退出了聊天室").arg(name));

    QJsonObject left;
    left.insert("type", "userdisconnected");
    left.insert("username", name);
    broadcast(left);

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
        QJsonObject left;
        left.insert("type", "userdisconnected");
        left.insert("username", name);
        broadcast(left);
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
