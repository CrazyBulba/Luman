#ifndef LOGWINDOW_H
#define LOGWINDOW_H

#include <QWidget>
#include <QCloseEvent>

namespace Ui {
class LogWindow;
}

class LogWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LogWindow(QWidget *parent = nullptr);
    ~LogWindow();

    void appendStr(const QString &str);


protected:
    void closeEvent(QCloseEvent *event) override;   // protected + override

private:
    Ui::LogWindow *ui;
};

#endif // LOGWINDOW_H
