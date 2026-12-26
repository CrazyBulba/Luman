#include "measengine.h"
#include "spectraldevices.h"
#include <QEventLoop>
#include <QTimer>
#include <QDebug>
#include <cmath>

MeasEngine::MeasEngine(SpectralDevices* devices, DeviceState* state, QObject* parent)
    : QObject(parent)
    , m_devices(devices)
    , m_state(state)
{
    if (m_devices)
    {
        // setWL has an extra grat argument; supply default 0 via lambda
        connect(this, &MeasEngine::requestSetWL, m_devices,
                [this](const QString& device, double wl) {
                    m_devices->setWL(device, wl, 0);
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
    return m_running;
}

bool MeasEngine::checkAbort()
{
    if (m_abort.loadAcquire())
    {
        emit requestAbortAll();
        emit logMessage("Scan aborted");
        emit aborted();
        m_running = false;
        return true;
    }
    return false;
}

bool MeasEngine::waitForReply(int timeoutMs)
{
    m_replyReceived = false;
    m_replyOk = false;

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);

    timer.start(timeoutMs);

    while (!m_replyReceived && timer.isActive())
    {
        if (m_abort.loadAcquire())
        {
            loop.quit();
            return false;
        }
        loop.processEvents(QEventLoop::AllEvents, 50);
    }

    return m_replyReceived && m_replyOk;
}

void MeasEngine::onCommandFinished(const QString&, quint64, bool success, const QString&)
{
    m_replyOk = success;
    m_replyReceived = true;
}

void MeasEngine::onFrameReady(const QVector<quint16>& buffer)
{
    m_lastFrame = buffer;
    m_replyOk = true;
    m_replyReceived = true;
}

void MeasEngine::runWavelengthScan(const QString& mono, double startWL, double stopWL, double step)
{
    if (!m_devices || !m_state)
    {
        emit error("MeasEngine: devices or state not set");
        return;
    }
    if (m_running)
    {
        emit error("MeasEngine: already running");
        return;
    }
    if (step <= 0.0)
    {
        emit error("MeasEngine: step must be > 0");
        return;
    }

    m_abort.storeRelease(0);
    m_running = true;

    emit logMessage(QString("Scan %1: %2 → %3 step %4")
                    .arg(mono).arg(startWL).arg(stopWL).arg(step));

    const int total = static_cast<int>(std::abs(stopWL - startWL) / step) + 1;
    int current = 0;

    double wl = startWL;
    const double dir = (stopWL >= startWL) ? 1.0 : -1.0;
    step = std::abs(step) * dir;

    while ((dir > 0 && wl <= stopWL + 1e-6) || (dir < 0 && wl >= stopWL - 1e-6))
    {
        if (checkAbort())
            return;

        ++current;
        emit progress(current, total);

        emit requestSetWL(mono, wl);
        if (!waitForReply(35000))
        {
            if (checkAbort()) return;
            emit error(QString("Failed setWL %1").arg(wl));
            m_running = false;
            return;
        }

        if (checkAbort()) return;

        emit requestAcquire();
        if (!waitForReply(15000))
        {
            if (checkAbort()) return;
            emit error("Failed acquire");
            m_running = false;
            return;
        }

        double sum = 0.0;
        for (auto v : m_lastFrame)
            sum += v;

        emit pointReady(wl, sum);
        emit logMessage(QString("λ=%1 I=%2").arg(wl, 0, 'f', 2).arg(sum, 0, 'f', 1));

        wl += step;
    }

    emit logMessage("Scan finished");
    emit finished();
    m_running = false;
}
