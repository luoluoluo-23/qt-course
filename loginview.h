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
    void loginRequested(const QString &user, const QString &pwd);
    void registerRequested();

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
