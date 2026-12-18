#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>
#include <QPoint>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ChatClient;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_loginButtom_clicked();
    void on_sayButtom_clicked();
    void on_logoutButtom_clicked();

    void onClientConnected();
    void onClientDisconnected();
    void onClientError(const QString &text);
    void onJsonReceived(const QJsonObject &json);
    void onUserListContextMenu(const QPoint &pos);
    void sendPrivateMessage(const QString &to, const QString &text);

private:
    void appendMessage(const QString &text);
    void setLoginState(bool loggedIn);
    void parseServerAddress(QString *host, quint16 *port) const;

    Ui::MainWindow *ui;
    ChatClient *m_client = nullptr;
    QString m_userName;
    bool m_loggingOut = false;
};

#endif // MAINWINDOW_H
