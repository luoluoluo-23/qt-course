#include "loginview.h"
#include "ui_loginview.h"

#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent), ui(new Ui::LoginView)
{
    ui->setupUi(this);

    connect(ui->btnLogin, &QPushButton::clicked, this, &LoginView::onLoginClicked);
    connect(ui->btnRegister, &QPushButton::clicked, this, &LoginView::onRegisterClicked);
    connect(ui->editPwd, &QLineEdit::returnPressed, this, &LoginView::onLoginClicked);
}

LoginView::~LoginView()
{
    delete ui;
}

void LoginView::clearInput()
{
    ui->editPwd->clear();
    ui->editUser->setFocus();
}

QString LoginView::userName() const
{
    return ui->editUser->text().trimmed();
}

void LoginView::onLoginClicked()
{
    const QString user = ui->editUser->text().trimmed();
    const QString pwd = ui->editPwd->text();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入用户名和密码");
        return;
    }
    // 下一步：这里改成 Database::checkLogin() 去数据库里校验
    emit loginRequested(user, pwd);
}

void LoginView::onRegisterClicked()
{
    emit registerRequested();
}
