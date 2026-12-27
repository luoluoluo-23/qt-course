#pragma once
#include "style.h"
#include "controller.h"
class Records : public QWidget {
  public:
    Records(Controller *c, int type);
    void refresh();
    void trace(int i, QString direction, QString message);
    void exportCsv();

  private:
    void add(QStringList cells, int key = 0);
    Controller *control;
    int kind;
    QStandardItemModel model;
    QSortFilterProxyModel filter;
    QTableView *table = new QTableView;
    QCheckBox *showPulse = new QCheckBox("显示心跳");
    QPlainTextEdit *detail = new QPlainTextEdit;
};
