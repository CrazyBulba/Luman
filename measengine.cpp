#include "measengine.h"
#include "spectraldevices.h"
#include "devicecommand.h"
#include <QEventLoop>
#include <QStringList>
#include <QTimer>
#include <cmath>

namespace {

constexpr int kReplyMarginMs = 5000;
constexpr int kAbortPollMs = 50;

QString statusText(DeviceStatus s)
{
    switch (s) {
    case DeviceStatus::NotInit: return QStringLiteral("not initialized");
    case DeviceStatus::Ready:   return QStringLiteral("ready");
    case DeviceStatus::Busy:    return QStringLiteral("busy");
    case DeviceStatus::Hung:    return QStringLiteral("hung, run init");
    }
    return QStringLiteral("unknown");
}

} // namespace

MeasEngine::MeasEngine(SpectralDevices* devices, QObject* parent)
    : QObject(parent)
    , m_devices(devices)
{
    if (m_devices)
    {
        connect(this, &MeasEngine::requestSetWL, m_devices,
                [this](const QString& device, double wl, quint64 id) {
                    m_devices->setWL(device, wl, 0, id);
                });
        connect(this, &MeasEngine::requestAcquire, m_devices, &SpectralDevices::acquire);
        connect(this, &MeasEngine::requestAbortAll, m_devices, &SpectralDevices::abortAll);

        connect(m_devices, &SpectralDevices::commandFinished, this, &MeasEngine::onCommandFinished);
        connect(m_devices, &SpectralDevices::frameReady,      this, &MeasEngine::onFrameReady);
    }
}

MeasEngine::~MeasEngine()
{
    requestAbort();
}

void MeasEngine::requestAbort()
{
    m_abort.storeRelease(1);
}

bool MeasEngine::isRunning() const
{
    return m_running.loadAcquire() != 0;
}

bool MeasEngine::checkAbort()
{
    if (!m_abort.loadAcquire())
        return false;

    emit requestAbortAll();
    m_running.storeRelease(0);
    emit logMessage("Scan aborted");
    emit aborted();
    return true;
}

void MeasEngine::beginRequest(const QString& device, quint64 id)
{
    m_pendingDevice = device;
    m_pendingId = id;
    m_replyOk = false;
}

bool MeasEngine::awaitReply(int timeoutMs)
{
    QEventLoop loop;
    m_loop = &loop;

    QTimer deadline;
    deadline.setSingleShot(true);
    connect(&deadline, &QTimer::timeout, &loop, &QEventLoop::quit);

    QTimer poll;
    connect(&poll, &QTimer::timeout, &loop, [this, &loop] {
        if (m_abort.loadAcquire())
            loop.quit();
    });

    deadline.start(timeoutMs + kReplyMarginMs);
    poll.start(kAbortPollMs);
    loop.exec();

    const bool replied = m_pendingId != 0 && m_replyOk;
    m_loop = nullptr;
    m_pendingId = 0;
    m_pendingDevice.clear();
    return replied;
}

void MeasEngine::onCommandFinished(const QString& device, quint64 id, bool success, const QString&)
{
    if (!m_loop || id != m_pendingId || device != m_pendingDevice)
        return;

    m_replyOk = success;
    m_loop->quit();
}

void MeasEngine::onFrameReady(const QVector<quint16>& buffer, quint64 id)
{
    if (!m_loop || id != m_pendingId)
        return;

    m_lastFrame = buffer;
}

void MeasEngine::runWavelengthScan(const ScanParams& p)
{
    if (!m_devices)
    {
        emit error("MeasEngine: devices not set");
        return;
    }
    if (isRunning())
    {
        emit error("MeasEngine: already running");
        return;
    }
    if (p.step <= 0.0)
    {
        emit error("MeasEngine: step must be > 0");
        return;
    }

    const QStringList required{p.mono, QStringLiteral("HS101")};
    for (const QString& dev : required)
    {
        const DeviceStatus s = m_devices->status(dev);
        if (s != DeviceStatus::Ready)
        {
            emit error(QString("MeasEngine: %1 is %2").arg(dev, statusText(s)));
            return;
        }
    }

    m_abort.storeRelease(0);
    m_running.storeRelease(1);
    emit started();

    emit logMessage(QString("Scan %1: %2 → %3 step %4")
                    .arg(p.mono).arg(p.startWL).arg(p.stopWL).arg(p.step));

    const int total = static_cast<int>(std::floor(std::abs(p.stopWL - p.startWL) / p.step + 1e-9)) + 1;
    const double dir = (p.stopWL >= p.startWL) ? 1.0 : -1.0;
    const double step = std::abs(p.step) * dir;

    for (int i = 0; i < total; ++i)
    {
        if (checkAbort())
            return;

        const double wl = p.startWL + i * step;
        emit progress(i + 1, total);

        const quint64 setId = m_nextId++;
        beginRequest(p.mono, setId);
        emit requestSetWL(p.mono, wl, setId);
        if (!awaitReply(motionTimeouts.grating))
        {
            if (checkAbort()) return;
            m_running.storeRelease(0);
            emit error(QString("Failed setWL %1").arg(wl));
            return;
        }

        if (checkAbort())
            return;

        const quint64 acqId = m_nextId++;
        m_lastFrame.clear();
        beginRequest(QStringLiteral("HS101"), acqId);
        emit requestAcquire(acqId, p.acquireTimeoutMs);
        if (!awaitReply(p.acquireTimeoutMs) || m_lastFrame.isEmpty())
        {
            if (checkAbort()) return;
            m_running.storeRelease(0);
            emit error("Failed acquire");
            return;
        }

        double sum = 0.0;
        for (auto v : m_lastFrame)
            sum += v;

        emit pointReady(wl, sum);
        emit logMessage(QString("λ=%1 I=%2").arg(wl, 0, 'f', 2).arg(sum, 0, 'f', 1));
    }

    emit logMessage("Scan finished");
    m_running.storeRelease(0);
    emit finished();
}
