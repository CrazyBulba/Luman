#ifndef DEVICETHREAD_H
#define DEVICETHREAD_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QMutex>
#include <QAtomicInt>
#include "devicecommand.h"

class DevCtrl;
class CCD_HS101;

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
    void stop();

    void enqueue(const DeviceCommand& cmd);

    DevCtrl* mono() const { return m_mono; }
    CCD_HS101* ccd() const { return m_ccd; }
    QString deviceName() const { return m_deviceName; }

signals:
    void commandFinished(quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer);
    void logMessage(const QString& str);
    void error(const QString& message);

private slots:
    void onThreadStarted();
    void processNext();

private:
    bool execute(const DeviceCommand& cmd);

    Kind m_kind;
    QString m_deviceName;

    QThread m_thread;
    QQueue<DeviceCommand> m_queue;
    QMutex m_mutex;
    QAtomicInt m_stop{0};
    QAtomicInt m_abortFlag{0};
    QAtomicInt m_processing{0};   // prevents redundant queued invocations

    DevCtrl* m_mono = nullptr;
    CCD_HS101* m_ccd = nullptr;

    quint64 m_nextId = 1;
};

#endif // DEVICETHREAD_H
