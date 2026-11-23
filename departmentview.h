#ifndef DEPARTMENTVIEW_H
#define DEPARTMENTVIEW_H

#include <QWidget>

namespace Ui { class DepartmentView; }

class DepartmentView : public QWidget
{
    Q_OBJECT
public:
    explicit DepartmentView(QWidget *parent = nullptr);
    ~DepartmentView();

private slots:
    void onSearchClicked();
    void onAddClicked();
    void onDeleteClicked();
    void onModifyClicked();

private:
    Ui::DepartmentView *ui;
};

#endif // DEPARTMENTVIEW_H
