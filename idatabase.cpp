#include "idatabase.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

// 数据库文件 lab3.db 放在工程根目录。程序可能从 build/debug、
// build/release 或者 Qt Creator 的影子构建目录里启动，所以这里按
// 顺序试几个相对位置，谁先存在就用谁。
static QString findDatabaseFile()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString curDir = QDir::currentPath();

    QStringList candidates;
    candidates << appDir + "/lab3.db"
               << appDir + "/../../lab3.db"
               << appDir + "/../../lab3/lab3.db"
               << appDir + "/../../../lab3/lab3.db"
               << curDir + "/lab3.db"
               << curDir + "/../../lab3.db"
               << curDir + "/../../lab3/lab3.db";

    for (const QString &c : candidates) {
        if (QFile::exists(c))
            return QFileInfo(c).absoluteFilePath();
    }

    // 一个都没找到时返回视频里那种相对路径，让 open() 去报错
    return appDir + "/../../lab3.db";
}

IDatabase::IDatabase(QObject *parent) : QObject(parent)
{
    ininDatabase();
}

void IDatabase::ininDatabase()
{
    database = QSqlDatabase::addDatabase("QSQLITE"); //添加  SQL LITE数据库驱动
    QString aFile = findDatabaseFile();
    database.setDatabaseName(aFile); //设置数据库名称
    qDebug() << "database file:" << aFile;

    if (!database.open()) { //打开数据库
        qDebug() << "failed to open database";
    } else
        qDebug() << "open database is ok";
}

QString IDatabase::userLogin(QString userName, QString password)
{
//    return "loginOK";
    QSqlQuery query; //查询出当前记录的所有字段
    query.prepare("select username,password from user where username = :USER");
    query.bindValue(":USER", userName);
    query.exec();
    if (query.first() && query.value("username").isValid()) {
        QString passwd = query.value("password").toString();
        if (passwd == password) {
            return "loginOK";
        } else {
            return "wrongPassword";
        }

    } else {
        qDebug() << "no such user";
        return "wrongUserName";
    }
}

QStringList IDatabase::userInfo(QString userName)
{
    QStringList info;
    QSqlQuery query;
    query.prepare("select fullname,student_no from user where username = :USER");
    query.bindValue(":USER", userName);
    if (query.exec() && query.first()) {
        info << query.value("fullname").toString()
             << query.value("student_no").toString();
    }
    return info;
}
