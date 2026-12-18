#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatclient.h"

#include <QAction>
#include <QInputDialog>
#include <QJsonArray>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QTime>

namespace {
const quint16 kDefaultPort = 1967;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_client = new ChatClient(this);
    connect(m_client, &ChatClient::connected, this, &MainWindow::onClientConnected);
    connect(m_client, &ChatClient::disconnected, this, &MainWindow::onClientDisconnected);
    connect(m_client, &ChatClient::errorMessage, this, &MainWindow::onClientError);
    connect(m_client, &ChatClient::jsonReceived, this, &MainWindow::onJsonReceived);

    // 界面上没填地址时给个默认值，方便本机测试
    if (ui->serverEdit->text().trimmed().isEmpty())
        ui->serverEdit->setText(QString("127.0.0.1:%1").arg(kDefaultPort));

    // 右键在线用户 -> 发私聊消息
    ui->listWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->listWidget, &QListWidget::customContextMenuRequested,
            this, &MainWindow::onUserListContextMenu);

    ui->stackedWidget->setCurrentWidget(ui->loginpage);
    ui->listWidget->clear();
    ui->sayButtom->setEnabled(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::parseServerAddress(QString *host, quint16 *port) const
{
    const QString text = ui->serverEdit->text().trimmed();
    const int colon = text.lastIndexOf(':');
    if (colon > 0) {
        bool ok = false;
        const uint value = text.mid(colon + 1).toUInt(&ok);
        *host = text.left(colon);
        *port = (ok && value > 0 && value <= 65535) ? static_cast<quint16>(value) : kDefaultPort;
    } else {
        *host = text;
        *port = kDefaultPort;
    }

    if (host->isEmpty())
        *host = "127.0.0.1";
}

void MainWindow::on_loginButtom_clicked()
{
    const QString name = ui->uesrnameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::information(this, "提示", "先起个昵称再进聊天室");
        ui->uesrnameEdit->setFocus();
        return;
    }

    QString host;
    quint16 port = kDefaultPort;
    parseServerAddress(&host, &port);

    m_userName = name;
    m_loggingOut = false;
    ui->loginButtom->setEnabled(false);
    m_client->connectToServer(host, port);
}

void MainWindow::onClientConnected()
{
    // 连上之后先自报家门，服务器登记昵称并广播用户列表
    QJsonObject login;
    login.insert("type", "login");
    login.insert("username", m_userName);
    m_client->sendJson(login);

    setLoginState(true);
    appendMessage(QString("已连接到服务器，当前昵称：%1（右键右侧在线用户可发私聊）").arg(m_userName));
}

void MainWindow::onClientDisconnected()
{
    setLoginState(false);

    if (m_loggingOut) {
        appendMessage("你已退出聊天室");
    } else {
        appendMessage("与服务器的连接已断开");
        QMessageBox::warning(this, "连接断开", "服务器已关闭或网络中断，已返回登录页。");
    }

    m_loggingOut = false;
    ui->listWidget->clear();
    ui->stackedWidget->setCurrentWidget(ui->loginpage);
    ui->loginButtom->setEnabled(true);
}

void MainWindow::onClientError(const QString &text)
{
    if (m_client->isConnected())
        return;

    ui->loginButtom->setEnabled(true);
    QMessageBox::warning(this, "连接失败",
                         QString("连不上服务器：%1\n请确认服务器已经启动。").arg(text));
}

void MainWindow::on_sayButtom_clicked()
{
    const QString text = ui->lineEdit->text().trimmed();
    if (text.isEmpty())
        return;

    if (!m_client->isConnected()) {
        QMessageBox::warning(this, "提示", "连接已断开，发送失败。");
        return;
    }

    QJsonObject message;
    message.insert("type", "message");
    message.insert("text", text);
    m_client->sendJson(message);

    // 服务器广播时会排除发送者，所以自己的发言在本机先显示一遍
    appendMessage(QString("[%1] 我：%2").arg(QTime::currentTime().toString("HH:mm:ss"), text));

    ui->lineEdit->clear();
    ui->lineEdit->setFocus();
}

void MainWindow::on_logoutButtom_clicked()
{
    QJsonObject logout;
    logout.insert("type", "logout");
    m_client->sendJson(logout);

    m_loggingOut = true;
    m_client->disconnectFromServer();
}

void MainWindow::onJsonReceived(const QJsonObject &json)
{
    const QString type = json.value("type").toString();

    if (type.compare("message", Qt::CaseInsensitive) == 0) {
        // 服务器补上了 sender 字段，告诉客户端这条是谁说的
        const QString sender = json.value("sender").toString();
        const QString text = json.value("text").toString().trimmed();
        if (text.isEmpty())
            return;

        const QString time = json.value("time").toString();
        if (time.isEmpty())
            appendMessage(QString("%1：%2").arg(sender, text));
        else
            appendMessage(QString("[%1] %2：%3").arg(time, sender, text));
    } else if (type.compare("newuser", Qt::CaseInsensitive) == 0) {
        // 有新用户进来：往右侧名单里加一行，并在聊天区提示一下
        const QString user = json.value("username").toString();
        if (user.isEmpty())
            return;

        if (ui->listWidget->findItems(user, Qt::MatchExactly).isEmpty())
            ui->listWidget->addItem(user);
        if (user != m_userName)
            appendMessage(QString("· %1 加入了聊天室").arg(user));
    } else if (type.compare("userleft", Qt::CaseInsensitive) == 0
               || type.compare("userdisconnected", Qt::CaseInsensitive) == 0) {
        const QString user = json.value("username").toString();
        if (user.isEmpty())
            return;

        const QList<QListWidgetItem *> items = ui->listWidget->findItems(user, Qt::MatchExactly);
        for (QListWidgetItem *item : items)
            delete ui->listWidget->takeItem(ui->listWidget->row(item));
        appendMessage(QString("· %1 离开了聊天室").arg(user));
    } else if (type == "system") {
        appendMessage(QString("· %1").arg(json.value("text").toString()));
    } else if (type.compare("private", Qt::CaseInsensitive) == 0) {
        // 私聊：服务器只发给收信人和发送者各一份
        const QString sender = json.value("sender").toString();
        const QString to = json.value("to").toString();
        const QString text = json.value("text").toString().trimmed();
        if (text.isEmpty())
            return;

        const QString time = json.value("time").toString();
        const QString stamp = time.isEmpty() ? QString() : QString("[%1] ").arg(time);
        if (sender == m_userName)
            appendMessage(QString("%1我 → %2（私聊）：%3").arg(stamp, to, text));
        else
            appendMessage(QString("%1%2 → 我（私聊）：%3").arg(stamp, sender, text));
    } else if (type == "userList") {
        ui->listWidget->clear();
        const QJsonArray users = json.value("users").toArray();
        for (const QJsonValue &value : users)
            ui->listWidget->addItem(value.toString());
    }
}

void MainWindow::onUserListContextMenu(const QPoint &pos)
{
    QListWidgetItem *item = ui->listWidget->itemAt(pos);
    if (!item)
        return;

    const QString user = item->text();
    if (user == m_userName)
        return;

    QMenu menu(this);
    QAction *action = menu.addAction(QString("给 %1 发私聊消息…").arg(user));
    if (menu.exec(ui->listWidget->viewport()->mapToGlobal(pos)) != action)
        return;

    bool ok = false;
    const QString text = QInputDialog::getText(this, "私聊",
                                               QString("发给 %1：").arg(user),
                                               QLineEdit::Normal, QString(), &ok).trimmed();
    if (!ok || text.isEmpty())
        return;

    sendPrivateMessage(user, text);
}

void MainWindow::sendPrivateMessage(const QString &to, const QString &text)
{
    if (!m_client->isConnected()) {
        QMessageBox::warning(this, "提示", "连接已断开，发送失败。");
        return;
    }

    QJsonObject message;
    message.insert("type", "private");
    message.insert("to", to);
    message.insert("text", text);
    m_client->sendJson(message);

    ui->lineEdit->clear();
    ui->lineEdit->setFocus();
}

void MainWindow::appendMessage(const QString &text)
{
    ui->textEdit->append(text);
}

void MainWindow::setLoginState(bool loggedIn)
{
    if (loggedIn) {
        ui->stackedWidget->setCurrentWidget(ui->chatpage);
        ui->sayButtom->setEnabled(true);
        ui->lineEdit->setFocus();
    } else {
        ui->sayButtom->setEnabled(false);
    }
}
