#ifndef DEVICETHREAD_H
#define DEVICETHREAD_H

#include <QObject>
#include <QThread>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QAtomicInt>
#include "devicecommand.h"

class DevCtrl;
class CCD_HS101;

/**
 * Lives in its own QThread.
 * Owns the device object (DevCtrl or CCD_HS101) and a priority command queue.
 * Processes commands sequentially, supports Abort (clears queue + flag).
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

    // Accessors (valid after start, from any thread via queued calls only)
    DevCtrl* mono() const { return m_mono; }
    CCD_HS101* ccd() const { return m_ccd; }
    QString deviceName() const { return m_deviceName; }

signals:
    void commandFinished(quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer);
    void logMessage(const QString& str);
    void error(const QString& message);

public slots:
    void process();   // entry point after moveToThread

private:
    bool execute(const DeviceCommand& cmd);
    void clearQueue();

    Kind m_kind;
    QString m_deviceName;

    QThread m_thread;
    QQueue<DeviceCommand> m_queue;
    QMutex m_mutex;
    QWaitCondition m_cond;
    QAtomicInt m_stop{0};
    QAtomicInt m_abortFlag{0};

    DevCtrl* m_mono = nullptr;
    CCD_HS101* m_ccd = nullptr;

    quint64 m_nextId = 1;
};

#endif // DEVICETHREAD_H
