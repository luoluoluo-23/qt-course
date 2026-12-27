#pragma once
#include "wire.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>
#include <QStringList>

class Store {
  public:
    Store();
    ~Store();
    bool open(QString path);
    QSqlQuery query(QString sql, QVariantList args = {});
    QVariant one(QString sql, QVariantList args = {});
    QString code();
    void audit(int i, int k, QString who, QString action, QString detail = {});
    void alarm(int i, int k, QString kind, bool active);
    void overdue();
    bool begin();
    bool finish();
    QString error;

  private:
    QSqlDatabase db;
    bool failed = false;
};
QString nowText();
