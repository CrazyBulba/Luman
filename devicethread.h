#ifndef DEVICETHREAD_H
#define DEVICETHREAD_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QMutex>
#include <QAtomicInt>
#include <QTimer>
#include <QVariantMap>
#include <functional>
#include <windows.h>
#include "devicecommand.h"

class DevCtrl;
class CCD_HS101;

enum class DeviceStatus { NotInit, Ready, Busy, Hung, Lost };
Q_DECLARE_METATYPE(DeviceStatus)

/**
 * Lives in its own QThread (normal event loop).
 * Owns the device object and a priority command queue.
 *
 * Monochromators: all DLL calls run in this thread (Devctrl.dll thread affinity).
 * CCD: blocking calls run in a temporary worker so a hung socket can be timed out.
 */
class DeviceThread : public QObject
{
    Q_OBJECT
public:
    enum class Kind { Mono, CCD };

    explicit DeviceThread(Kind kind, const QString& deviceName, QObject* parent = nullptr);
    ~DeviceThread() override;

    void start();
    void shutdown();

    void enqueue(const DeviceCommand& cmd);

    DevCtrl* mono() const { return m_mono; }
    CCD_HS101* ccd() const { return m_ccd; }
    QString deviceName() const { return m_deviceName; }
    DeviceStatus status() const { return static_cast<DeviceStatus>(m_status.loadAcquire()); }

signals:
    void statusChanged(const QString& device, DeviceStatus status);
    void telemetry(const QString& device, const QVariantMap& values);
    void commandFinished(quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer, quint64 id);
    void valueReady(const QString& device, quint64 id, double value);
    void settingsRead(const QString& device, const QVariantMap& settings);
    void logMessage(const QString& str);
    void error(const QString& message);
    void deviceHung(const QString& device, const QString& message);

private slots:
    void onThreadStarted();
    void onThreadFinished();
    void processNext();
    void onPollTick();

private:
    bool execute(const DeviceCommand& cmd);
    void setStatus(DeviceStatus s);
    void settleAfterAbort();
    void pollDevice();
    // Marks the device Hung and emits deviceHung.
    void markHung(const QString& reason);
    // CCD only: runs a blocking DLL call in a temporary thread with timeout.
    // On timeout the device is marked Hung; the worker is left to finish.
    bool runBlockingCcd(const std::function<bool()>& fn, int timeoutMs);

    Kind m_kind;
    QString m_deviceName;

    QThread* m_thread = nullptr;
    QQueue<DeviceCommand> m_queue;
    QMutex m_mutex;
    QAtomicInt m_stop{0};
    QAtomicInt m_abortFlag{0};
    QAtomicInt m_processing{0};
    QAtomicInt m_status{static_cast<int>(DeviceStatus::NotInit)};
    QAtomicInt m_pollPending{0};
    QTimer* m_pollTimer = nullptr;

    DevCtrl* m_mono = nullptr;
    CCD_HS101* m_ccd = nullptr;
    QThread* m_ccdWorker = nullptr;   // temporary worker for CCD blocking calls
    bool m_hung = false;
    bool m_settling = false;
    bool m_abortedInit = false;

    quint64 m_nextId = 1;
};

#endif // DEVICETHREAD_H
