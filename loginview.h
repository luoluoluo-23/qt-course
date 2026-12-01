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
    // 登录成功（目前只校验非空，接数据库后改成查到记录才发）
    void loginSuccess();
    void registerRequested();

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
