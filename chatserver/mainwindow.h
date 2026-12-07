#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringList>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ChatServer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_startstopButtom_clicked();
    void onServerLog(const QString &text);
    void onUserListChanged(const QStringList &users);

private:
    void appendLog(const QString &text);

    Ui::MainWindow *ui;
    ChatServer *m_server = nullptr;
};

#endif // MAINWINDOW_H
