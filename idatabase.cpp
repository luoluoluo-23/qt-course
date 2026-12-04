#include "idatabase.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QUuid>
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
    } else {
        // SQLite 默认不检查外键，每个连接都要手动打开一次
        QSqlQuery pragma(database);
        pragma.exec("PRAGMA foreign_keys = ON");
        qDebug() << "open database is ok";
    }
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

bool IDatabase::initPatientModel()
{
    // 患者页每次进来都会 new 一个新的 PatientView，但模型只应该有一份：
    // 否则每进一次页面就多一个模型，而且之前搜过的条件也会丢
    if (patientTabModel != nullptr)
        return true;

    patientTabModel = new QSqlTableModel(this, database);
    patientTabModel->setTable("patient");
    patientTabModel->setEditStrategy(
        QSqlTableModel::OnManualSubmit);//数据保存方式，OnManualSubmit ， OnRowChange
    patientTabModel->setSort(patientTabModel->fieldIndex("name"), Qt::AscendingOrder); //排序
    if (!(patientTabModel->select()))//查询数据
        return false;

    // 表格里显示的列名（不设的话就是数据库里的英文字段名）
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("ID"), Qt::Horizontal, "编号");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("ID_CARD"), Qt::Horizontal, "身份证");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("NAME"), Qt::Horizontal, "姓名");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("SEX"), Qt::Horizontal, "性别");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("DOB"), Qt::Horizontal, "出生日期");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("HEIGHT"), Qt::Horizontal, "身高");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("WEIGHT"), Qt::Horizontal, "体重");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("MOBILEPHONE"), Qt::Horizontal, "手机号");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("AGE"), Qt::Horizontal, "年龄");
    patientTabModel->setHeaderData(patientTabModel->fieldIndex("CREATEDTIMESTAMP"), Qt::Horizontal, "创建时间");

    thePatientSelection = new QItemSelectionModel(patientTabModel);
    return true;
}

int IDatabase::addNewPatient()
{
    patientTabModel->insertRow(patientTabModel->rowCount(),
                               QModelIndex()); //在末尾添加一个记录

    QModelIndex curIndex = patientTabModel->index(patientTabModel->rowCount() - 1,
                                                  1); //创建最后一行的ModelIndex

    int curRecNo = curIndex.row();
    QSqlRecord curRec = patientTabModel->record(curRecNo); //获取当前记录
    curRec.setValue("CREATEDTIMESTAMP", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    curRec.setValue("ID", QUuid::createUuid().toString(QUuid::WithoutBraces));

    patientTabModel->setRecord(curRecNo, curRec);

    return curIndex.row();
}

bool IDatabase::searchPatient(QString filter)
{
    patientTabModel->setFilter(filter);
    return patientTabModel->select();
}

bool IDatabase::deleteCurrentPatient()
{
    QModelIndex curIndex = thePatientSelection->currentIndex(); //获取当前选择单元格的模型索引
    if (!curIndex.isValid())                                    //没有选中任何行
        return false;

    patientTabModel->removeRow(curIndex.row());
    bool ok = patientTabModel->submitAll();
    patientTabModel->select();
    return ok;
}

bool IDatabase::submitPatientEdit()
{
    return patientTabModel->submitAll();
}

void IDatabase::revertPatientEdit()
{
    patientTabModel->revertAll();
}
