#ifndef WELCOMEVIEW_H
#define WELCOMEVIEW_H

#include <QWidget>

namespace Ui { class WelcomeView; }

class WelcomeView : public QWidget
{
    Q_OBJECT
public:
    explicit WelcomeView(QWidget *parent = nullptr);
    ~WelcomeView();

    void setUserInfo(const QString &name, const QString &studentNo);

signals:
    void departmentClicked();
    void doctorClicked();
    void patientClicked();

private:
    Ui::WelcomeView *ui;
};

#endif // WELCOMEVIEW_H
