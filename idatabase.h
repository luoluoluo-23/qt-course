#ifndef IDATABASE_H
#define IDATABASE_H

#include <QItemSelectionModel>
#include <QObject>
#include <QSqlDatabase>
#include <QSqlTableModel>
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

    // 给别的页面直接拿去查（科室/医生这种只读列表用）
    QSqlDatabase sqlDatabase() const { return database; }

    // ---- 患者表：模型和选择模型放在这里，让多个页面共用一份 ----
    // 页面被压栈/出栈时会销毁，模型放在单例里才不会跟着没了
    QSqlTableModel *patientTabModel = nullptr;
    QItemSelectionModel *thePatientSelection = nullptr;

    bool initPatientModel();
    int addNewPatient();
    bool searchPatient(QString filter);
    bool deleteCurrentPatient();
    bool submitPatientEdit();
    void revertPatientEdit();

private:
    explicit IDatabase(QObject *parent = nullptr);
    IDatabase(IDatabase const &)          = delete;
    void operator=(IDatabase const &)     = delete;

    void ininDatabase();

    QSqlDatabase database;
signals:

};

#endif // IDATABASE_H
