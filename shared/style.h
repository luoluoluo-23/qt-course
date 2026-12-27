#pragma once
#include <QtWidgets>
#include "wire.h"

namespace UiKit {
inline QLabel *label(QString text, QString role = {}) {
    auto l = new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setObjectName(role);
    return l;
}
inline QPushButton *button(QString text, QString role = {}) {
    auto b = new QPushButton(text);
    b->setObjectName(role);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
inline QVBoxLayout *card(QBoxLayout *layout, int stretch = 0) {
    auto box = new QFrame;
    box->setObjectName("card");
    auto col = new QVBoxLayout(box);
    col->setContentsMargins(18, 16, 18, 16);
    col->setSpacing(12);
    layout->addWidget(box, stretch);
    return col;
}
inline QHBoxLayout *row(QBoxLayout *layout) {
    auto r = new QHBoxLayout;
    r->setSpacing(10);
    layout->addLayout(r);
    return r;
}
inline QComboBox *selector() {
    auto c = new QComboBox;
    for (int i = 0; i < 3; ++i)
        c->addItem(QString(QChar('A' + i)) + "   " + station(i));
    return c;
}
inline void theme(QApplication &app) {
    app.setStyle("Fusion");
    app.setFont(QFont("Microsoft YaHei UI", 10));
    QPixmap pix(64, 64);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#116966"));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(0, 0, 64, 64, 12, 12);
    painter.setPen(QPen(Qt::white, 3));
    painter.drawRoundedRect(12, 11, 40, 42, 4, 4);
    painter.drawLine(32, 11, 32, 53);
    painter.drawLine(12, 32, 32, 32);
    painter.drawLine(40, 27, 40, 37);
    painter.end();
    app.setWindowIcon(QIcon(pix));
    app.setStyleSheet(R"(
    QWidget{color:#19394a;font-size:14px;} QMainWindow,QDialog,QWidget#root{background:#f0f4f7;}
    QFrame#card{background:white;border:1px solid #dbe4e9;border-radius:12px;}
    QFrame#top{background:#112f41;border-radius:10px;} QLabel#brand{color:white;font-weight:bold;font-size:19px;}
    QLabel#headline{font-size:21px;font-weight:bold;} QLabel#section{font-size:16px;font-weight:bold;}
    QLabel#number{color:#105e5d;font-weight:bold;font-size:25px;} QLabel#hint{color:#627b88;font-size:13px;}
    QLabel#notice{background:#e1efef;color:#135c5b;border-radius:7px;padding:10px;}
    QPushButton,QComboBox,QLineEdit,QSpinBox{background:#fff;border:1px solid #ccdbe0;border-radius:7px;padding:8px 13px;min-height:20px;}
    QComboBox{padding-right:24px;} QComboBox::drop-down{border:none;width:22px;} QComboBox QAbstractItemView{background:white;selection-background-color:#116966;}
    QPushButton:hover{border-color:#18837e;background:#eef8f7;} QPushButton:pressed{background:#d5e9e9;}
    QPushButton#primary,QPushButton:checked{background:#116966;color:white;border-color:#116966;font-weight:bold;}
    QPushButton#primary:hover{background:#0e5754;} QPushButton:disabled,QPushButton#primary:disabled{background:#edf1f3;border-color:#e3e9ec;color:#91a2a9;}
    QLineEdit:focus,QComboBox:focus{border-color:#116966;} QLineEdit#pin{font-family:Consolas;font-size:28px;padding:12px;}
    QTableView,QPlainTextEdit{background:white;alternate-background-color:#f5f8fa;gridline-color:#e7edf0;border:1px solid #e1e8ec;border-radius:6px;selection-background-color:#d7eeec;selection-color:#134f51;}
    QHeaderView::section{background:#eaf1f4;padding:9px;color:#456372;border:none;font-weight:bold;}
    QTabWidget::pane{border:none;} QTabBar::tab{background:transparent;padding:11px 17px;border-bottom:3px solid transparent;}
    QTabBar::tab:selected{color:#116966;font-weight:bold;border-bottom:3px solid #116966;}
    QCheckBox{spacing:7px;} QToolTip{background:white;color:#173c47;padding:6px;}
    )");
}
inline bool login(QWidget *parent, bool admin) {
    QDialog d(parent);
    d.setWindowTitle("演示账号登录");
    d.setMinimumWidth(390);
    auto shell = new QVBoxLayout(&d);
    shell->setContentsMargins(18, 18, 18, 18);
    auto layout = card(shell);
    auto account = admin ? QString("admin") : QString("courier");
    auto pass = admin ? QString("admin123") : QString("courier123");
    layout->addWidget(label(admin ? "快递柜管理端  ·  管理员" : "投件服务  ·  快递员", "headline"));
    layout->addWidget(label("演示账号  " + account + "     密码  " + pass, "hint"));
    auto user = new QLineEdit(account), pwd = new QLineEdit;
    pwd->setEchoMode(QLineEdit::Password);
    pwd->setPlaceholderText("输入演示密码");
    layout->addWidget(user);
    layout->addWidget(pwd);
    auto status = label("仅用于本机课程演示", "hint");
    layout->addWidget(status);
    auto enter = button("登  录", "primary");
    enter->setDefault(true);
    layout->addWidget(enter);
    pwd->setFocus();
    QObject::connect(enter, &QPushButton::clicked, &d, [&] {
        if (user->text() == account && pwd->text() == pass)
            d.accept();
        else
            status->setText("账号或密码错误，请重试");
    });
    return d.exec() == QDialog::Accepted;
}
} // namespace UiKit
