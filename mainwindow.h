#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <SpectralDevices.h>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();




private:
    SpectralDevices* deviceManager;

    void cmdSend();
    void dispatchCMD(QString);

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
