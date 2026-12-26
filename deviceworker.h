#ifndef DEVICEWORKER_H
#define DEVICEWORKER_H

#include <QObject>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QAtomicInt>
#include "devicecommand.h"

/**
 * Base worker that owns a command queue and processes it in its own thread.
 *
 * SpectralDevices posts DeviceCommand instances; the worker executes them
 * sequentially and emits commandFinished.
 *
 * Concrete subclasses (MonoWorker, CcdWorker) implement execute().
 */
class DeviceWorker : public QObject
{
    Q_OBJECT
public:
    explicit DeviceWorker(QObject* parent = nullptr);
    ~DeviceWorker() override;

    void enqueue(const DeviceCommand& cmd);
    void requestStop();

signals:
    void commandFinished(const QString& description, bool success);
    void logMessage(const QString& str);
    void error(const QString& message);

public slots:
    void processQueue();   // called once the object is moved to the worker thread

protected:
    virtual bool execute(const DeviceCommand& cmd) = 0;

    QQueue<DeviceCommand> m_queue;
    QMutex m_mutex;
    QWaitCondition m_cond;
    QAtomicInt m_stop{0};
};

#endif // DEVICEWORKER_H
