#ifndef LOGINVIEW_H
#define LOGINVIEW_H

#include <QWidget>

namespace Ui { class LoginView; }

class LoginView : public QWidget
{
    Q_OBJECT
public:
    explicit LoginView(QWidget *parent = nullptr);
    ~LoginView();

    void clearInput();
    QString userName() const;

signals:
    // 用户名密码在数据库里校验通过
    void loginSuccess();
    void registerRequested();

private slots:
    // 按钮对象名 btSignIn，靠 Qt 的自动连接触发
    void on_btSignIn_clicked();
    void onRegisterClicked();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
