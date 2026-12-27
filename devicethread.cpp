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
#include <vector>
#include <windows.h>

DeviceThread::DeviceThread(Kind kind, const QString& deviceName, QObject* parent)
    : QObject(parent)
    , m_kind(kind)
    , m_deviceName(deviceName)
{
    m_thread = new QThread;
    moveToThread(m_thread);
    connect(m_thread, &QThread::started, this, &DeviceThread::onThreadStarted);
    connect(m_thread, &QThread::finished, this, &DeviceThread::onThreadFinished, Qt::DirectConnection);
}

DeviceThread::~DeviceThread()
{
    shutdown();
}

void DeviceThread::start()
{
    if (!m_thread->isRunning())
        m_thread->start();
}

void DeviceThread::shutdown()
{
    m_stop.storeRelease(1);
    if (!m_thread)
        return;
    m_thread->quit();
    if (m_thread->wait(3000))
    {
        delete m_thread;
        m_thread = nullptr;
    }
    else
    {
        qWarning() << m_deviceName << "thread did not stop in time, leaked";
    }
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
            m_pollPending.storeRelease(0);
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
    connect(worker, &QThread::finished, this, [this, worker] {
        if (m_worker == worker)
            m_worker = nullptr;
        for (auto it = m_orphans.begin(); it != m_orphans.end();)
        {
            if (it->worker == worker)
            {
                delete it->mono;
                it = m_orphans.erase(it);
            }
            else
            {
                ++it;
            }
        }
        if (m_settling && !m_hung)
        {
            DeviceCommand settle;
            settle.type = DeviceCommand::Type::Custom;
            settle.priority = DeviceCommand::Priority::High;
            settle.device = m_deviceName;
            settle.description = "settle after abort";
            settle.action = [this] { settleAfterAbort(); };
            enqueue(settle);
        }
        m_settling = false;
        worker->deleteLater();
    });
    worker->start();

    QElapsedTimer timer;
    timer.start();
    while (!worker->isFinished())
    {
        if (m_abortFlag.loadAcquire())
        {
            m_settling = true;
            emit error(QString("%1: operation aborted, device may still be moving").arg(m_deviceName));
            return false;
        }
        if (timer.elapsed() > timeoutMs)
        {
            m_hung = true;
            const QString text = QString("%1: no response within %2 ms. Power-cycle the device and run init.")
                                     .arg(m_deviceName).arg(timeoutMs);
            emit error(text);
            emit deviceHung(m_deviceName, text);
            return false;
        }
        QThread::msleep(50);
    }

    m_worker = nullptr;
    return *result;
}

void DeviceThread::setStatus(DeviceStatus s)
{
    if (status() == s)
        return;
    m_status.storeRelease(static_cast<int>(s));
    emit statusChanged(m_deviceName, s);
}

void DeviceThread::settleAfterAbort()
{
    if (m_kind == Kind::Mono && m_mono)
    {
        runBlocking(
            [mono = m_mono] { return mono->waitForDevice(motionTimeouts.grating); },
            motionTimeouts.grating);
        if (m_hung || m_worker)
            return;

        QThread::msleep(motionTimeouts.abortSettleMs);
        if (!m_abortedInit)
            emit settingsRead(m_deviceName, m_mono->getSpectrDeviceCfg());
    }

    setStatus(m_abortedInit ? DeviceStatus::NotInit : DeviceStatus::Ready);
    m_abortedInit = false;
}

void DeviceThread::onPollTick()
{
    if (status() != DeviceStatus::Ready || m_hung || m_worker)
        return;
    if (!m_pollPending.testAndSetAcquire(0, 1))
        return;

    DeviceCommand poll;
    poll.type = DeviceCommand::Type::Poll;
    poll.priority = DeviceCommand::Priority::Low;
    poll.device = m_deviceName;
    poll.timeoutMs = pollConfig.timeoutMs;
    poll.description = "poll";
    enqueue(poll);
}

void DeviceThread::pollDevice()
{
    if (m_kind == Kind::CCD && m_ccd)
    {
        auto telem = std::make_shared<QVariantMap>();
        const bool ok = runBlocking(
            [ccd = m_ccd, telem] { return ccd->readCameraState(*telem); },
            pollConfig.timeoutMs);
        if (ok)
        {
            emit telemetry(m_deviceName, *telem);
        }
        else if (!m_hung && !m_worker)
        {
            emit logMessage(QString("%1: poll failed, connection lost").arg(m_deviceName));
            setStatus(DeviceStatus::Lost);
        }
        return;
    }

    if (m_kind == Kind::Mono && m_mono)
    {
        const bool connected = runBlocking(
            [mono = m_mono] { return mono->checkConnection(); },
            pollConfig.timeoutMs);
        if (!connected)
        {
            if (!m_hung && !m_worker)
            {
                emit logMessage(QString("%1: poll failed, connection lost").arg(m_deviceName));
                setStatus(DeviceStatus::Lost);
            }
            return;
        }

        auto wl = std::make_shared<float>(0.0f);
        const bool ok = runBlocking(
            [mono = m_mono, wl] { return mono->getWaveLength(0, wl.get()); },
            pollConfig.timeoutMs);
        if (ok)
        {
            QVariantMap telem;
            telem.insert("WL", static_cast<double>(*wl));
            emit telemetry(m_deviceName, telem);
        }
    }
}

void DeviceThread::onThreadStarted()
{
    if (m_kind == Kind::Mono)
        m_mono = new DevCtrl;
    else
        m_ccd = new CCD_HS101;

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(pollConfig.intervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &DeviceThread::onPollTick);
    m_pollTimer->start();

    emit logMessage(QString("DeviceThread %1 started").arg(m_deviceName));
}

void DeviceThread::onThreadFinished()
{
    if (m_pollTimer)
        m_pollTimer->stop();

    if (m_worker && m_worker->isRunning())
    {
        qWarning() << m_deviceName << "hung operation still running, device objects not released";
        return;
    }
    delete m_mono;
    m_mono = nullptr;
    delete m_ccd;
    m_ccd = nullptr;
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

        if (cmd.type == DeviceCommand::Type::Poll)
        {
            m_pollPending.storeRelease(0);
            if (status() == DeviceStatus::Ready && !m_hung && !m_worker && !m_abortFlag.loadAcquire())
                pollDevice();
            continue;
        }

        if (m_abortFlag.loadAcquire())
        {
            emit commandFinished(cmd.id, false, "Skipped (abort)");
            continue;
        }

        const bool recovery = cmd.type == DeviceCommand::Type::Load
                              || (m_kind == Kind::CCD && cmd.type == DeviceCommand::Type::Init);
        if (m_hung && !recovery)
        {
            emit commandFinished(cmd.id, false, "Rejected: device hung, run init");
            continue;
        }
        if (status() == DeviceStatus::Lost && !recovery)
        {
            emit commandFinished(cmd.id, false, "Rejected: connection lost, run init");
            continue;
        }

        emit logMessage(QString("Exec: %1").arg(cmd.description));

        const bool initCmd = cmd.type == DeviceCommand::Type::Load || cmd.type == DeviceCommand::Type::Init;
        const DeviceStatus prev = status();
        setStatus(DeviceStatus::Busy);

        bool ok = false;
        try {
            ok = execute(cmd);
        } catch (...) {
            emit error(QString("Exception in %1").arg(cmd.description));
            ok = false;
        }

        if (m_hung)
            setStatus(DeviceStatus::Hung);
        else if (m_worker)
            m_abortedInit = m_abortedInit || initCmd;
        else if (status() == DeviceStatus::Busy)
            setStatus(initCmd ? (ok ? DeviceStatus::Ready : DeviceStatus::NotInit) : prev);

        emit commandFinished(cmd.id, ok, cmd.description);
    }

    m_processing.storeRelease(0);
}

bool DeviceThread::execute(const DeviceCommand& cmd)
{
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

            if (m_hung)
            {
                if (m_worker)
                    m_orphans.append(Orphan{m_worker, m_mono});
                else
                    delete m_mono;
                m_worker = nullptr;
                m_mono = new DevCtrl;
                m_hung = false;
                emit logMessage(QString("%1: device object recreated after hang").arg(m_deviceName));
            }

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
        {
            const float wl = cmd.params.value("WL").toFloat();
            const int grat = cmd.params.value("GR", 0).toInt();
            const int timeout = cmd.timeoutMs;
            return runBlocking(
                [mono = m_mono, wl, grat, timeout] {
                    return mono->setWL(wl, grat, false) && mono->waitForDevice(timeout);
                },
                timeout);
        }

        case DeviceCommand::Type::SetAll:
        {
            const QVariantMap s = cmd.params;
            const int timeout = cmd.timeoutMs;
            const bool motion = DeviceCommand::motionTimeoutMs(s) > 0;

            auto body = [mono = m_mono, s, timeout, motion] {
                if (s.contains("GR"))
                    mono->setTurret(s.value("GR").toInt());

                if (s.contains("WL"))
                    mono->setWL(s.value("WL").toFloat(), s.value("GR", 0).toInt(), false);

                if (s.contains("FLTR"))
                    mono->setFilter(0, s.value("FLTR").toInt());
                if (s.contains("FLTRAUTO"))
                    mono->setFilterAuto(0, s.value("FLTRAUTO").toBool());

                if (s.contains("SHTR1"))
                    mono->setShutter(0, s.value("SHTR1").toBool());
                if (s.contains("SHTR2"))
                    mono->setShutter(1, s.value("SHTR2").toBool());

                if (s.contains("INSLIT1"))
                    mono->setSlitWidth(0, s.value("INSLIT1").toFloat());
                if (s.contains("OUTSLIT2"))
                    mono->setSlitWidth(1, s.value("OUTSLIT2").toFloat());
                if (s.contains("SLT1"))
                    mono->setSlitWidth(0, s.value("SLT1").toFloat());
                if (s.contains("SLT2"))
                    mono->setSlitWidth(1, s.value("SLT2").toFloat());

                if (s.contains("Mirror"))
                    mono->setMirror(0, s.value("Mirror").toInt());
                if (s.contains("CURREXIT"))
                    mono->setMirror(0, s.value("CURREXIT").toInt());

                return motion ? mono->waitForDevice(timeout) : true;
            };

            return motion ? runBlocking(body, timeout) : body();
        }

        case DeviceCommand::Type::Wait:
            return runBlocking(
                [mono = m_mono, timeout = cmd.timeoutMs] { return mono->waitForDevice(timeout); },
                cmd.timeoutMs);

        case DeviceCommand::Type::ReadDispersion:
        {
            float nmPerPixel = 0.0f;
            const bool ok = m_mono->getDispersion(cmd.params.value("GR", 0).toInt(), &nmPerPixel);
            if (ok)
                emit valueReady(m_deviceName, cmd.id, nmPerPixel);
            return ok;
        }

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
            if (m_hung)
            {
                if (m_worker)
                {
                    emit error(QString("%1: busy, previous operation still running").arg(m_deviceName));
                    return false;
                }
                delete m_ccd;
                m_ccd = new CCD_HS101;
                m_hung = false;
                emit logMessage(QString("%1: camera object recreated after hang").arg(m_deviceName));
            }
            return runBlocking(
                [ccd = m_ccd] { return ccd->loadDll() && ccd->loadCamera(); },
                cmd.timeoutMs);

        case DeviceCommand::Type::Acquire:
        {
            auto buf = std::make_shared<std::vector<uint16_t>>(1024);
            const bool ok = runBlocking(
                [ccd = m_ccd, buf] { return ccd->readFrame(buf->data()); },
                cmd.timeoutMs);
            if (!ok)
                return false;

            QVector<quint16> v(buf->begin(), buf->end());
            emit frameReady(v, cmd.id);
            return true;
        }

        case DeviceCommand::Type::SetAll:
        {
            const QVariantMap s = cmd.params;
            const bool applied = runBlocking(
                [ccd = m_ccd, s] { return ccd->applySettings(s); },
                cmd.timeoutMs);
            if (!applied)
                return false;

            const QVariantMap cfg = m_ccd->readCCDParam();
            emit settingsRead(m_deviceName, cfg);
            emit logMessage(QString("SetAll %1: readback %2 keys").arg(m_deviceName).arg(cfg.size()));
            return !cfg.isEmpty();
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
