#pragma once
#include "controller.h"
#include "style.h"
class Stats : public QWidget {
    Controller *control;
    int delivered[7] = {}, picked[7] = {}, used[3] = {};
    QString days[7];
    void paintEvent(QPaintEvent *) override;
    void exportData();

  public:
    explicit Stats(Controller *c);
    void refresh();
};
