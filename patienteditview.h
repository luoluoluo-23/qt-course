#ifndef PATIENTEDITVIEW_H
#define PATIENTEDITVIEW_H

#include <QWidget>

namespace Ui { class PatientEditView; }

/**
 * @brief 编辑/新增患者信息页
 *
 * 注意：它现在是普通 QWidget 页面（不是 QDialog），
 * 由 MasterView 压进 QStackedWidget 里显示。
 */
class PatientEditView : public QWidget
{
    Q_OBJECT
public:
    explicit PatientEditView(QWidget *parent = nullptr);
    ~PatientEditView();

signals:
    void saved();
    void canceled();

private slots:
    void onSaveClicked();
    void onCancelClicked();

private:
    Ui::PatientEditView *ui;
};

#endif // PATIENTEDITVIEW_H
