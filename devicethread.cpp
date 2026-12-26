#include "devicethread.h"
#include "devctrl/devctrl.h"
#include "ccd/ccd_hs101.h"
#include <QDebug>
#include <algorithm>

DeviceThread::DeviceThread(Kind kind, const QString& deviceName, QObject* parent)
    : QObject(parent)
    , m_kind(kind)
    , m_deviceName(deviceName)
{
    moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, this, &DeviceThread::process);
}

DeviceThread::~DeviceThread()
{
    stop();
}

void DeviceThread::start()
{
    if (!m_thread.isRunning())
        m_thread.start();
}

void DeviceThread::stop()
{
    m_stop.storeRelease(1);
    m_cond.wakeAll();
    m_thread.quit();
    m_thread.wait(3000);
}

void DeviceThread::enqueue(const DeviceCommand& cmd)
{
    QMutexLocker lock(&m_mutex);

    DeviceCommand c = cmd;
    if (c.id == 0)
        c.id = m_nextId++;

    if (c.type == DeviceCommand::Type::Abort)
    {
        m_queue.clear();
        m_abortFlag.storeRelease(1);
    }

    // Insert by priority (lower number = higher priority)
    auto it = std::find_if(m_queue.begin(), m_queue.end(),
                           [&](const DeviceCommand& existing) {
                               return static_cast<int>(c.priority) < static_cast<int>(existing.priority);
                           });
    m_queue.insert(it, c);

    m_cond.wakeOne();
}

void DeviceThread::clearQueue()
{
    QMutexLocker lock(&m_mutex);
    m_queue.clear();
}

void DeviceThread::process()
{
    // Create device object in this thread
    if (m_kind == Kind::Mono)
        m_mono = new DevCtrl;
    else
        m_ccd = new CCD_HS101;

    emit logMessage(QString("DeviceThread %1 started").arg(m_deviceName));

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

        if (cmd.type == DeviceCommand::Type::Abort)
        {
            m_abortFlag.storeRelease(0);
            emit commandFinished(cmd.id, true, "Aborted");
            continue;
        }

        if (m_abortFlag.loadAcquire())
        {
            emit commandFinished(cmd.id, false, "Skipped (abort)");
            continue;
        }

        emit logMessage(QString("Exec: %1").arg(cmd.description));

        bool ok = false;
        try {
            ok = execute(cmd);
        } catch (...) {
            emit error(QString("Exception in %1").arg(cmd.description));
            ok = false;
        }

        emit commandFinished(cmd.id, ok, cmd.description);
    }

    delete m_mono;
    delete m_ccd;
    m_mono = nullptr;
    m_ccd = nullptr;

    emit logMessage(QString("DeviceThread %1 stopped").arg(m_deviceName));
}

bool DeviceThread::execute(const DeviceCommand& cmd)
{
    if (m_kind == Kind::Mono && m_mono)
    {
        switch (cmd.type)
        {
        case DeviceCommand::Type::SetWL:
            return m_mono->setWL(cmd.params.value("WL").toFloat(),
                                 cmd.params.value("GR", 0).toInt(), false)
                   && m_mono->waitForDevice(cmd.timeoutMs);

        case DeviceCommand::Type::SetAll:
            // Minimal: WL + wait. Full parameter set can be expanded.
            if (cmd.params.contains("WL"))
                m_mono->setWL(cmd.params.value("WL").toFloat(),
                              cmd.params.value("GR", 0).toInt(), false);
            return m_mono->waitForDevice(cmd.timeoutMs);

        case DeviceCommand::Type::Wait:
            return m_mono->waitForDevice(cmd.timeoutMs);

        case DeviceCommand::Type::Read:
            // readback is done by orchestrator via signal; here just succeed
            return true;

        default:
            if (cmd.action) { cmd.action(); return true; }
            return false;
        }
    }
    else if (m_kind == Kind::CCD && m_ccd)
    {
        switch (cmd.type)
        {
        case DeviceCommand::Type::Init:
            return m_ccd->loadDll() && m_ccd->loadCamera();

        case DeviceCommand::Type::Acquire:
        {
            uint16_t buf[1024] = {};
            if (!m_ccd->readFrame(buf))
                return false;
            QVector<quint16> v(1024);
            for (int i = 0; i < 1024; ++i) v[i] = buf[i];
            emit frameReady(v);
            return true;
        }

        case DeviceCommand::Type::Read:
            return !m_ccd->readCCDParam().isEmpty();

        default:
            if (cmd.action) { cmd.action(); return true; }
            return false;
        }
    }

    return false;
}
