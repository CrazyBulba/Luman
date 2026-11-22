#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <spectraldevices.h>
#include "QVariantMap"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public:

    using WidgetCallback = std::function<void(QWidget*)>;


private slots:
    void on_startButton_clicked();

private:

    void parseToGUI(const QVariantMap& dm160, const QVariantMap& ms7504, const QVariantMap& ccd);

    SpectralDevices* deviceManager;

    void cmdSend();
    void dispatchCMD(QString);

    bool loadAll();

    void parseWidgetSignals();
    void collectData_DM160(QWidget* w);
    void collectData_MS7504(QWidget* w);
    void collectData_CCD1(QWidget* w);
    void onWidgetChanged(QWidget* w);
    void connectWidget(QWidget* w);




private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
