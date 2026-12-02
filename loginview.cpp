#include "loginview.h"
#include "ui_loginview.h"

#include "idatabase.h"

#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginView)
{
    ui->setupUi(this);

    // ui->btSignIn 走 on_btSignIn_clicked() 自动连接，不用手写 connect
    connect(ui->btnRegister, &QPushButton::clicked, this, &LoginView::onRegisterClicked);
    connect(ui->inputUserPassword, &QLineEdit::returnPressed, this, &LoginView::on_btSignIn_clicked);
}

LoginView::~LoginView()
{
    delete ui;
}

void LoginView::clearInput()
{
    ui->inputUserPassword->clear();
    ui->inputUserName->setFocus();
}

QString LoginView::userName() const
{
    return ui->inputUserName->text().trimmed();
}

void LoginView::on_btSignIn_clicked()
{
    const QString user = ui->inputUserName->text().trimmed();
    const QString pwd = ui->inputUserPassword->text();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入用户名和密码");
        return;
    }

    QString status = IDatabase::getInstance().userLogin(ui->inputUserName->text(),
                                                       ui->inputUserPassword->text());

    if (status == "loginOK")
        emit loginSuccess();
    else if (status == "wrongPassword")
        QMessageBox::warning(this, "登录失败", "密码不正确");
    else
        QMessageBox::warning(this, "登录失败", "用户名不存在");
}

void LoginView::onRegisterClicked()
{
    emit registerRequested();
}
