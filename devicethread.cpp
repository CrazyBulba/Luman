#include "devicethread.h"
#include "devctrl/devctrl.h"
#include "ccd/ccd_hs101.h"
#include "comportindex.h"
#include <QDebug>
#include <QElapsedTimer>
#include <QMetaObject>
#include <QThread>
#include <algorithm>
#include <memory>
#include <windows.h>

DeviceThread::DeviceThread(Kind kind, const QString& deviceName, QObject* parent)
    : QObject(parent)
    , m_kind(kind)
    , m_deviceName(deviceName)
{
    moveToThread(&m_thread);
    connect(&m_thread, &QThread::started, this, &DeviceThread::onThreadStarted);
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
    m_thread.quit();
    m_thread.wait(3000);
}

void DeviceThread::enqueue(const DeviceCommand& cmd)
{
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

        auto it = std::find_if(m_queue.begin(), m_queue.end(),
                               [&](const DeviceCommand& existing) {
                                   return static_cast<int>(c.priority) < static_cast<int>(existing.priority);
                               });
        m_queue.insert(it, c);
    }

    if (m_processing.testAndSetAcquire(0, 1))
        QMetaObject::invokeMethod(this, "processNext", Qt::QueuedConnection);
}

bool DeviceThread::runBlocking(const std::function<bool()>& fn, int timeoutMs)
{
    if (m_worker)
    {
        emit error(QString("%1: busy, previous operation still running").arg(m_deviceName));
        return false;
    }

    auto result = std::make_shared<bool>(false);
    QThread* worker = QThread::create([fn, result] { *result = fn(); });
    m_worker = worker;
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QThread::finished, this, [this, worker] {
        if (m_worker == worker)
            m_worker = nullptr;
    });
    worker->start();

    QElapsedTimer timer;
    timer.start();
    while (!worker->isFinished())
    {
        if (m_abortFlag.loadAcquire())
        {
            emit error(QString("%1: operation aborted, device may still be moving").arg(m_deviceName));
            return false;
        }
        if (timer.elapsed() > timeoutMs)
        {
            emit error(QString("%1: operation timeout after %2 ms, device may still be busy")
                       .arg(m_deviceName).arg(timeoutMs));
            return false;
        }
        QThread::msleep(50);
    }

    m_worker = nullptr;
    return *result;
}

void DeviceThread::onThreadStarted()
{
    if (m_kind == Kind::Mono)
        m_mono = new DevCtrl;
    else
        m_ccd = new CCD_HS101;

    emit logMessage(QString("DeviceThread %1 started").arg(m_deviceName));
}

void DeviceThread::processNext()
{
    while (!m_stop.loadAcquire())
    {
        DeviceCommand cmd;

        {
            QMutexLocker lock(&m_mutex);
            if (m_queue.isEmpty())
            {
                m_processing.storeRelease(0);
                return;
            }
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

    m_processing.storeRelease(0);
}

bool DeviceThread::execute(const DeviceCommand& cmd)
{
    auto timedOut = [&](QElapsedTimer& t, int limit) {
        return m_abortFlag.loadAcquire() || t.elapsed() > limit;
    };

    if (m_kind == Kind::Mono && m_mono)
    {
        switch (cmd.type)
        {
        case DeviceCommand::Type::Load:
        {
            const QString comPort = cmd.params.value("comPort").toString();
            const HWND hwnd = reinterpret_cast<HWND>(cmd.params.value("hwnd").toULongLong());

            const QStringList ports = ComPortIndex::enumerate();
            emit logMessage(QString("COM ports (SetupAPI order): [%1]").arg(ports.join(", ")));

            const int ordinal = ComPortIndex::indexOf(comPort);
            if (ordinal <= 0 || ordinal > 255)
            {
                emit error(QString("COM port %1 not found in system list").arg(comPort));
                return false;
            }

            emit logMessage(QString("Loading %1: %2 → ordinal %3 (1-based)")
                            .arg(m_deviceName, comPort).arg(ordinal));

            const bool success = runBlocking(
                [mono = m_mono, hwnd, ordinal, name = m_deviceName] {
                    return mono->loadDevice(hwnd, static_cast<uint8_t>(ordinal), name, true);
                },
                cmd.timeoutMs);
            emit logMessage(success
                            ? QString("%1 loaded (ordinal %2)").arg(m_deviceName).arg(ordinal)
                            : QString("%1 load failed (ordinal %2)").arg(m_deviceName).arg(ordinal));
            return success;
        }

        case DeviceCommand::Type::SetWL:
            if (!m_mono->setWL(cmd.params.value("WL").toFloat(),
                               cmd.params.value("GR", 0).toInt(), false))
                return false;
            return m_mono->waitForDevice(cmd.timeoutMs);

        case DeviceCommand::Type::SetAll:
        {
            const auto& s = cmd.params;

            if (s.contains("GR"))
                m_mono->setTurret(s.value("GR").toInt());

            if (s.contains("WL"))
                m_mono->setWL(s.value("WL").toFloat(), s.value("GR", 0).toInt(), false);

            if (s.contains("FLTR"))
                m_mono->setFilter(0, s.value("FLTR").toInt());
            if (s.contains("FLTRAUTO"))
                m_mono->setFilterAuto(0, s.value("FLTRAUTO").toBool());

            if (s.contains("SHTR1"))
                m_mono->setShutter(0, s.value("SHTR1").toBool());
            if (s.contains("SHTR2"))
                m_mono->setShutter(1, s.value("SHTR2").toBool());

            if (s.contains("INSLIT1"))
                m_mono->setSlitWidth(0, s.value("INSLIT1").toFloat());
            if (s.contains("OUTSLIT2"))
                m_mono->setSlitWidth(1, s.value("OUTSLIT2").toFloat());
            if (s.contains("SLT1"))
                m_mono->setSlitWidth(0, s.value("SLT1").toFloat());
            if (s.contains("SLT2"))
                m_mono->setSlitWidth(1, s.value("SLT2").toFloat());

            if (s.contains("Mirror"))
                m_mono->setMirror(0, s.value("Mirror").toInt());
            if (s.contains("CURREXIT"))
                m_mono->setMirror(0, s.value("CURREXIT").toInt());

            return m_mono->waitForDevice(cmd.timeoutMs);
        }

        case DeviceCommand::Type::Wait:
            return m_mono->waitForDevice(cmd.timeoutMs);

        case DeviceCommand::Type::Read:
        {
            const QVariantMap cfg = m_mono->getSpectrDeviceCfg();
            emit settingsRead(m_deviceName, cfg);
            emit logMessage(QString("Read %1: %2 keys").arg(m_deviceName).arg(cfg.size()));
            return !cfg.isEmpty();
        }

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
        {
            QElapsedTimer timer;
            timer.start();
            bool ok = m_ccd->loadDll() && m_ccd->loadCamera();
            if (timedOut(timer, cmd.timeoutMs))
            {
                emit error("CCD Init timeout or aborted");
                return false;
            }
            return ok;
        }

        case DeviceCommand::Type::Acquire:
        {
            QElapsedTimer timer;
            timer.start();
            uint16_t buf[1024] = {};
            bool ok = m_ccd->readFrame(buf);
            if (timedOut(timer, cmd.timeoutMs))
            {
                emit error("CCD Acquire timeout or aborted");
                return false;
            }
            if (!ok)
                return false;

            QVector<quint16> v(1024);
            for (int i = 0; i < 1024; ++i)
                v[i] = buf[i];
            emit frameReady(v);
            return true;
        }

        case DeviceCommand::Type::Read:
        {
            const QVariantMap cfg = m_ccd->readCCDParam();
            emit settingsRead(m_deviceName, cfg);
            emit logMessage(QString("Read %1: %2 keys").arg(m_deviceName).arg(cfg.size()));
            return !cfg.isEmpty();
        }

        default:
            if (cmd.action) { cmd.action(); return true; }
            return false;
        }
    }

    return false;
}
