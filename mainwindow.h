#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <spectraldevices.h>
#include "QVariantMap"
#include "devicestate.h"
#include "logwindow.h"
#include "viewer/SpectrumView.h"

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



    void appendLog(const QString &str);

    void cmdSend();
    void dispatchCMD(QString);

    bool loadAll();

    void parseWidgetSignals();
    void collectData_DM160(QWidget* w);
    void collectData_MS7504(QWidget* w);
    void collectData_CCD1(QWidget* w);
    void onWidgetChanged(QWidget* w);
    void connectWidget(QWidget* w);


private slots:
    void showLogWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    SpectralDevices* deviceManager;
    SpectrumView *spectrumView;
    DeviceState *deviceState;
    LogWindow *m_logWindow = nullptr;

    Ui::MainWindow *ui;

};
#endif // MAINWINDOW_H
