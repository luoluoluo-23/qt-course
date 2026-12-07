#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatserver.h"

#include <QHostAddress>
#include <QMessageBox>
#include <QTime>

namespace {
const quint16 kServerPort = 1967;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    appendLog("就绪，点「启动服务器」开始监听");
}

MainWindow::~MainWindow()
{
    if (m_server != nullptr) {
        m_server->stopServer();
        delete m_server;
    }
    delete ui;
}

void MainWindow::on_startstopButtom_clicked()
{
    // 没启动就启动，已经启动就停掉
    if (m_server == nullptr) {
        m_server = new ChatServer(this);
        connect(m_server, &ChatServer::logMessage, this, &MainWindow::onServerLog);
        connect(m_server, &ChatServer::userListChanged, this, &MainWindow::onUserListChanged);

        if (!m_server->listen(QHostAddress::Any, kServerPort)) {
            const QString error = m_server->errorString();
            delete m_server;
            m_server = nullptr;
            QMessageBox::critical(this, "启动失败",
                                  QString("无法监听 %1 端口：%2").arg(kServerPort).arg(error));
            appendLog(QString("启动失败：%1").arg(error));
            return;
        }

        ui->startstopButtom->setText("停止服务器");
        appendLog(QString("服务器已启动，监听端口 %1").arg(kServerPort));
    } else {
        m_server->stopServer();
        delete m_server;
        m_server = nullptr;
        ui->startstopButtom->setText("启动服务器");
    }
}

void MainWindow::onServerLog(const QString &text)
{
    appendLog(text);
}

void MainWindow::onUserListChanged(const QStringList &users)
{
    if (users.isEmpty())
        appendLog("当前没有用户在线");
    else
        appendLog(QString("在线用户（%1）：%2").arg(users.size()).arg(users.join("、")));
}

void MainWindow::appendLog(const QString &text)
{
    ui->plainTextEdit->appendPlainText(
                QString("[%1] %2").arg(QTime::currentTime().toString("HH:mm:ss"), text));
}
