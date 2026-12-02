#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QStringList>
#include <QtSql>

/**
 * @brief 数据库访问类（单例）
 *
 * 整个程序里数据库连接只开一次，所有页面都通过
 * IDatabase::getInstance() 拿到同一个对象，避免同一个
 * 数据库被反复打开、互相锁住。
 */
class IDatabase : public QObject
{
    Q_OBJECT
public:

    static IDatabase &getInstance()
    {
        static IDatabase instance;
        return instance;
    }

    // 校验用户名 / 密码，返回 "loginOK" / "wrongPassword" / "wrongUserName"
    QString userLogin(QString userName, QString password);

    // 取用户资料：返回 [FULLNAME, STUDENT_NO]，找不到时返回空表
    QStringList userInfo(QString userName);

private:
    explicit IDatabase(QObject *parent = nullptr);
    IDatabase(IDatabase const &)          = delete;
    void operator=(IDatabase const &)     = delete;

    void ininDatabase();

    QSqlDatabase database;
signals:

};

#endif // IDATABASE_H
