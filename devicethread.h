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
 * Commands are processed via queued processNext() so the event loop stays alive.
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
    struct Orphan {
        QThread* worker;
        DevCtrl* mono;
    };

    bool execute(const DeviceCommand& cmd);
    // Runs a blocking DLL call in a temporary worker thread, polling abort and timeout.
    // A timed-out worker keeps running; the device stays busy until it returns.
    bool runBlocking(const std::function<bool()>& fn, int timeoutMs);
    void setStatus(DeviceStatus s);
    // Verifies the device after an aborted operation before it is reported Ready.
    void settleAfterAbort();
    // Health probe of the device; runs in the device thread only while Ready.
    void pollDevice();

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
    QThread* m_worker = nullptr;
    QList<Orphan> m_orphans;
    bool m_hung = false;
    bool m_settling = false;
    bool m_abortedInit = false;

    quint64 m_nextId = 1;
};

#endif // DEVICETHREAD_H
