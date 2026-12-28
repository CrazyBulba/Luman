#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <spectraldevices.h>
#include "QVariantMap"
#include "devicestate.h"
#include "logwindow.h"
#include "measengine.h"
#include "viewer/SpectrumView.h"

class QThread;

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
    void on_PU_P1_StartButton_clicked();
    void on_PU_P2_StartButton_clicked();
    void on_PU_P2_StopButton_clicked();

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
    void onDeviceStatusChanged(const QString& device, DeviceStatus status);
    void onTelemetry(const QString& device, const QVariantMap& values);
    void onScanStarted();
    void onScanStopped();
    void onSpectrumFrameReady(const QVector<double>& wavelength, const QVector<double>& intensity);
    void onSingleFrameReady(const QVector<quint16>& frame);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void updateScanControls();

    SpectralDevices* deviceManager;
    SpectrumView *spectrumView;
    DeviceState *deviceState;
    LogWindow *m_logWindow = nullptr;

    QThread* m_measThread = nullptr;
    MeasEngine* m_measEngine = nullptr;
    bool m_scanRunning = false;
    bool m_overheatWarned = false;
    bool m_wlWarned = false;
    QVector<double> m_panoramaX;
    QVector<double> m_panoramaY;

    Ui::MainWindow *ui;

};
#endif // MAINWINDOW_H
