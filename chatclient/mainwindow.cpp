#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatclient.h"

#include <QJsonArray>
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
    login.insert("name", m_userName);
    m_client->sendJson(login);

    setLoginState(true);
    appendMessage(QString("已连接到服务器，当前昵称：%1").arg(m_userName));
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

    if (type == "message") {
        const QString name = json.value("name").toString();
        const QString text = json.value("text").toString();
        const QString time = json.value("time").toString();
        appendMessage(QString("[%1] %2：%3").arg(time, name, text));
    } else if (type == "system") {
        appendMessage(QString("· %1").arg(json.value("text").toString()));
    } else if (type == "userList") {
        ui->listWidget->clear();
        const QJsonArray users = json.value("users").toArray();
        for (const QJsonValue &value : users)
            ui->listWidget->addItem(value.toString());
    }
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
