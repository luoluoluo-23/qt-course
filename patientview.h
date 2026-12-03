#ifndef PATIENTVIEW_H
#define PATIENTVIEW_H

#include <QWidget>

namespace Ui { class PatientView; }

class PatientView : public QWidget
{
    Q_OBJECT
public:
    explicit PatientView(QWidget *parent = nullptr);
    ~PatientView();

signals:
    // 「添加」/「修改」按钮：请 MasterView 把编辑页压进栈，row 是模型里的行号
    void goPatientEditView(int row);

private slots:
    void onSearchClicked();
    void onAddClicked();
    void onDeleteClicked();
    void onModifyClicked();

private:
    Ui::PatientView *ui;
};

#endif // PATIENTVIEW_H
