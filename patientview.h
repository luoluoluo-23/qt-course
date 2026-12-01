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
    // 「添加」按钮：请 MasterView 把编辑页压进栈
    void goPatientEditView();

private slots:
    void onSearchClicked();
    void onAddClicked();
    void onDeleteClicked();
    void onModifyClicked();

private:
    Ui::PatientView *ui;
};

#endif // PATIENTVIEW_H
