#ifndef PATIENTEDITVIEW_H
#define PATIENTEDITVIEW_H

#include <QWidget>

class QDataWidgetMapper;

namespace Ui { class PatientEditView; }

/**
 * @brief 编辑/新增患者信息页
 *
 * 注意：它现在是普通 QWidget 页面（不是 QDialog），
 * 由 MasterView 压进 QStackedWidget 里显示。
 *
 * 页面上的输入框和 Patient 表的字段通过 QDataWidgetMapper 一一对应：
 * 只要告诉它当前是模型里的第几行（rowNo），输入框就会自动显示该行数据，
 * 反过来在输入框里改的内容也会立刻写回模型。
 */
class PatientEditView : public QWidget
{
    Q_OBJECT
public:
    explicit PatientEditView(QWidget *parent = nullptr, int rowNo = -1);
    ~PatientEditView();

signals:
    // 保存或取消后，请 MasterView 把这一页弹出栈
    void goPreviousView();

private slots:
    void onSaveClicked();
    void onCancelClicked();

private:
    Ui::PatientEditView *ui;
    QDataWidgetMapper *dataMapper;
};

#endif // PATIENTEDITVIEW_H
