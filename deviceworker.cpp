#include "deviceworker.h"
#include <QDebug>

DeviceWorker::DeviceWorker(QObject* parent)
    : QObject(parent)
{
}

DeviceWorker::~DeviceWorker()
{
    requestStop();
}

void DeviceWorker::enqueue(const DeviceCommand& cmd)
{
    QMutexLocker lock(&m_mutex);
    m_queue.enqueue(cmd);
    m_cond.wakeOne();
}

void DeviceWorker::requestStop()
{
    m_stop.storeRelease(1);
    m_cond.wakeAll();
}

void DeviceWorker::processQueue()
{
    while (!m_stop.loadAcquire())
    {
        DeviceCommand cmd;

        {
            QMutexLocker lock(&m_mutex);
            while (m_queue.isEmpty() && !m_stop.loadAcquire())
                m_cond.wait(&m_mutex);

            if (m_stop.loadAcquire())
                break;

            cmd = m_queue.dequeue();
        }

        emit logMessage(QString("Executing: %1").arg(cmd.description));

        bool ok = false;
        try {
            ok = execute(cmd);
        } catch (const std::exception& e) {
            emit error(QString("Exception in command %1: %2").arg(cmd.description, e.what()));
            ok = false;
        } catch (...) {
            emit error(QString("Unknown exception in command %1").arg(cmd.description));
            ok = false;
        }

        emit commandFinished(cmd.description, ok);
    }

    emit logMessage("DeviceWorker stopped");
}
