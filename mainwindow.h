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

    void loadAll();
    void readAll();

    void parseWidgetSignals();
    void onWidgetChanged(QWidget* w);
    void connectWidget(QWidget* w);
    QVariant widgetValue(QWidget* w);

    void blockInstrumentInterface();
    void applyHardwareConfigToWidgets();

private slots:
    void showLogWindow();
    void onDeviceHung(const QString &device, const QString &message);
    void setAll_clicked();
    void init_clicked();
    void read_clicked();
    void onDeviceStateChanged(const QString& deviceName, const QVariantMap& settings);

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
