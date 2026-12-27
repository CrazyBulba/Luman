#ifndef SPECTRALDEVICES_H
#define SPECTRALDEVICES_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVector>
#include <windows.h>
#include "devicestate.h"
#include "devicethread.h"

/**
 * Thin dispatcher.
 * Owns three DeviceThreads (DM160, MS7504, CCD).
 * Accepts high-level requests and enqueues DeviceCommands.
 * Forwards results via signals.
 */
class SpectralDevices : public QObject
{
    Q_OBJECT
public:
    explicit SpectralDevices(QObject *parent = nullptr);
    ~SpectralDevices();

    void setDeviceSettings(DeviceState* ptr);

    // Thread-safe: reads the status published by the device thread.
    DeviceStatus status(const QString& device) const;
    // Reads DeviceState: call from the GUI thread only.
    int acquireTimeoutMs() const;

    void startThreads();
    void shutdownThreads();

    // --- Compatibility wrappers (old API, now enqueue or stub) ---
    void load(const QString& deviceName, const QString& comPort, HWND hwnd);
    bool freeAllDevices();
    bool readAllDevices();
    void readFrame();
    bool setCurrWL(const QString& device, int wl);
    void showWindow();

    // Temporary buffer for old GUI path; prefer frameReady signal
    uint16_t ccdBuffer[1024] = {};

public slots:
    void setAll(const QString& device, quint64 id = 0);
    void readDispersion(const QString& device, int grat, quint64 id);
    void setWL(const QString& device, double wl, int grat = 0, quint64 id = 0);
    void acquire(quint64 id, int timeoutMs);
    void read(const QString& device);
    void initCCD();
    void abortAll();

signals:
    void deviceStatusChanged(const QString& device, DeviceStatus status);
    void commandFinished(const QString& device, quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer, quint64 id);
    void valueReady(const QString& device, quint64 id, double value);
    void writeToLog(const QString& str);
    void error(const QString& message);
    void deviceHung(const QString& device, const QString& message);
    void telemetry(const QString& device, const QVariantMap& values);

private slots:
    void onCommandFinished(const QString& device, quint64 id, bool success, const QString& description);
    void onFrameReady(const QVector<quint16>& buffer, quint64 id);
    void onSettingsRead(const QString& device, const QVariantMap& settings);
    void onDeviceLog(const QString& str);
    void onDeviceError(const QString& message);

private:
    DeviceThread* threadFor(const QString& device) const;

    DeviceThread* m_dm160 = nullptr;
    DeviceThread* m_ms7504 = nullptr;
    DeviceThread* m_ccd = nullptr;

    DeviceState* m_state = nullptr;
};

#endif // SPECTRALDEVICES_H
