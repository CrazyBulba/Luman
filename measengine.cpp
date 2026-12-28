#include "measengine.h"
#include "spectraldevices.h"
#include "devicecommand.h"
#include <QEventLoop>
#include <QStringList>
#include <QTimer>
#include <algorithm>
#include <cmath>

namespace {

constexpr int kReplyMarginMs = 5000;
constexpr int kAbortPollMs = 50;
constexpr int kDispersionTimeoutMs = 5000;
constexpr int kCcdPixels = 1024;
// Centre between pixels 511 and 512: pixel centres of a frame are symmetric around it.
constexpr double kCenterPixel = 511.5;

QString statusText(DeviceStatus s)
{
    switch (s) {
    case DeviceStatus::NotInit: return QStringLiteral("not initialized");
    case DeviceStatus::Ready:   return QStringLiteral("ready");
    case DeviceStatus::Busy:    return QStringLiteral("busy");
    case DeviceStatus::Hung:    return QStringLiteral("hung, run init");
    case DeviceStatus::Lost:    return QStringLiteral("connection lost, run init");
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
        connect(this, &MeasEngine::requestSetAll, m_devices, &SpectralDevices::setAll);
        connect(this, &MeasEngine::requestReadDispersion, m_devices, &SpectralDevices::readDispersion);
        connect(this, &MeasEngine::requestAbortAll, m_devices, &SpectralDevices::abortAll);

        connect(m_devices, &SpectralDevices::commandFinished, this, &MeasEngine::onCommandFinished);
        connect(m_devices, &SpectralDevices::frameReady,      this, &MeasEngine::onFrameReady);
        connect(m_devices, &SpectralDevices::valueReady,      this, &MeasEngine::onValueReady);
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
    m_replyValue = 0.0;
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

void MeasEngine::onValueReady(const QString& device, quint64 id, double value)
{
    if (!m_loop || id != m_pendingId || device != m_pendingDevice)
        return;

    m_replyValue = value;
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
    if (!(p.stopWL >= p.startWL))
    {
        emit error("MeasEngine: stop must be >= start");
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

    emit logMessage(QString("Scan %1: %2 → %3").arg(p.mono).arg(p.startWL).arg(p.stopWL));

    const quint64 setAllId = m_nextId++;
    beginRequest(QStringLiteral("HS101"), setAllId);
    emit requestSetAll(QStringLiteral("HS101"), setAllId);
    if (!awaitReply(ccdTimeouts.setAll))
    {
        if (checkAbort()) return;
        m_running.storeRelease(0);
        emit error("Failed SetAll HS101");
        return;
    }

    const quint64 dispId = m_nextId++;
    beginRequest(p.mono, dispId);
    emit requestReadDispersion(p.mono, 0, dispId);
    if (!awaitReply(kDispersionTimeoutMs) || !(m_replyValue > 0.0))
    {
        if (checkAbort()) return;
        m_running.storeRelease(0);
        emit error("Failed to read dispersion");
        return;
    }
    const double dispersion = m_replyValue;
    const double frameWidth = kCcdPixels * dispersion;
    const int total = std::max(1, static_cast<int>(std::ceil((p.stopWL - p.startWL) / frameWidth - 1e-9)));

    emit logMessage(QString("Dispersion %1 nm/px, frame %2 nm, %3 frames")
                    .arg(dispersion).arg(frameWidth).arg(total));

    for (int k = 0; k < total; ++k)
    {
        if (checkAbort())
            return;

        emit progress(k + 1, total);
        const double center = p.startWL + (k + 0.5) * frameWidth;

        const quint64 setId = m_nextId++;
        beginRequest(p.mono, setId);
        emit requestSetWL(p.mono, center, setId);
        if (!awaitReply(motionTimeouts.grating))
        {
            if (checkAbort()) return;
            m_running.storeRelease(0);
            emit error(QString("Failed setWL %1").arg(center));
            return;
        }

        if (checkAbort())
            return;

        const quint64 acqId = m_nextId++;
        m_lastFrame.clear();
        beginRequest(QStringLiteral("HS101"), acqId);
        emit requestAcquire(acqId, p.acquireTimeoutMs);
        if (!awaitReply(p.acquireTimeoutMs) || m_lastFrame.size() < kCcdPixels)
        {
            if (checkAbort()) return;
            m_running.storeRelease(0);
            emit error("Failed acquire");
            return;
        }

        QVector<double> wavelength(kCcdPixels);
        QVector<double> intensity(kCcdPixels);
        for (int px = 0; px < kCcdPixels; ++px)
        {
            wavelength[px] = center + (px - kCenterPixel) * dispersion;
            intensity[px] = m_lastFrame[px];
        }
        emit spectrumFrameReady(wavelength, intensity);
        emit logMessage(QString("Frame %1/%2 centre %3 nm").arg(k + 1).arg(total).arg(center, 0, 'f', 2));
    }

    emit logMessage("Scan finished");
    m_running.storeRelease(0);
    emit finished();
}

void MeasEngine::runSingleFrame(int acquireTimeoutMs)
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

    const QStringList required{QStringLiteral("MS7504"), QStringLiteral("HS101")};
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

    emit logMessage("Single frame started");

    const quint64 camId = m_nextId++;
    beginRequest(QStringLiteral("HS101"), camId);
    emit requestSetAll(QStringLiteral("HS101"), camId);
    if (!awaitReply(ccdTimeouts.setAll))
    {
        if (checkAbort()) return;
        m_running.storeRelease(0);
        emit error("Failed SetAll HS101");
        return;
    }

    const quint64 monoId = m_nextId++;
    beginRequest(QStringLiteral("MS7504"), monoId);
    emit requestSetAll(QStringLiteral("MS7504"), monoId);
    if (!awaitReply(motionTimeouts.grating))
    {
        if (checkAbort()) return;
        m_running.storeRelease(0);
        emit error("Failed SetAll MS7504");
        return;
    }

    if (checkAbort())
        return;

    const quint64 acqId = m_nextId++;
    m_lastFrame.clear();
    beginRequest(QStringLiteral("HS101"), acqId);
    emit requestAcquire(acqId, acquireTimeoutMs);
    if (!awaitReply(acquireTimeoutMs) || m_lastFrame.size() < kCcdPixels)
    {
        if (checkAbort()) return;
        m_running.storeRelease(0);
        emit error("Failed acquire");
        return;
    }

    emit singleFrameReady(m_lastFrame);
    emit logMessage("Single frame finished");
    m_running.storeRelease(0);
    emit finished();
}
