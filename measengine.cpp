#include "measengine.h"
#include <QDebug>
#include <cmath>

MeasEngine::MeasEngine(SpectralDevices* devices, DeviceState* state, QObject* parent)
    : QObject(parent)
    , m_devices(devices)
    , m_state(state)
{
}

MeasEngine::~MeasEngine()
{
    requestAbort();
}

void MeasEngine::requestAbort()
{
    m_abortRequested.storeRelease(1);
}

bool MeasEngine::isRunning() const
{
    return m_running;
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
        emit error("MeasEngine: scan already running");
        return;
    }

    if (step <= 0.0)
    {
        emit error("MeasEngine: step must be > 0");
        return;
    }

    m_abortRequested.storeRelease(0);
    m_running = true;

    emit logMessage(QString("Starting wavelength scan on %1: %2 → %3, step %4")
                    .arg(mono).arg(startWL).arg(stopWL).arg(step));

    const int totalSteps = static_cast<int>(std::abs(stopWL - startWL) / step) + 1;
    int currentStep = 0;

    double wl = startWL;
    const double direction = (stopWL >= startWL) ? 1.0 : -1.0;
    step = std::abs(step) * direction;

    while ((direction > 0 && wl <= stopWL + 1e-6) ||
           (direction < 0 && wl >= stopWL - 1e-6))
    {
        if (m_abortRequested.loadAcquire())
        {
            emit logMessage("Scan aborted by user");
            emit aborted();
            m_running = false;
            return;
        }

        ++currentStep;
        emit progress(currentStep, totalSteps);

        // 1. Set wavelength
        if (!stepSetWL(mono, wl))
        {
            emit error(QString("Failed to set WL %1 on %2").arg(wl).arg(mono));
            m_running = false;
            return;
        }

        // 2. Wait for device ready
        if (!stepWaitDevice(mono))
        {
            emit error(QString("Timeout waiting for %1").arg(mono));
            m_running = false;
            return;
        }

        // 3. Acquire frame
        if (!stepAcquireFrame())
        {
            emit error("Failed to acquire CCD frame");
            m_running = false;
            return;
        }

        // 4. Process frame (integral)
        double intensity = stepProcessFrame();

        // 5. Emit point
        emit pointReady(wl, intensity);
        emit logMessage(QString("Point: λ=%1, I=%2").arg(wl, 0, 'f', 2).arg(intensity, 0, 'f', 1));

        wl += step;
    }

    emit logMessage("Wavelength scan finished");
    emit finished();
    m_running = false;
}

bool MeasEngine::stepSetWL(const QString& mono, double wl)
{
    if (!m_devices)
        return false;

    // Используем существующий setCurrWL / setAll через DeviceState
    // Простой путь: пишем WL в DeviceState и вызываем setAll
    QString canon = mono;
    if (mono.contains("DM", Qt::CaseInsensitive))
        canon = "DM160";
    else if (mono.contains("MS", Qt::CaseInsensitive))
        canon = "MS7504";

    m_state->setValue(canon, "WL", wl);
    m_devices->setAll(canon);

    return true;   // setAll пока не возвращает статус; позже уточнить
}

bool MeasEngine::stepWaitDevice(const QString& mono, int timeoutMs)
{
    Q_UNUSED(mono)
    Q_UNUSED(timeoutMs)

    // waitForDevice уже вызывается внутри setAll_DM160 / setAll_MS7504
    // Дополнительное ожидание при необходимости можно добавить здесь
    return true;
}

bool MeasEngine::stepAcquireFrame()
{
    if (!m_devices)
        return false;

    m_devices->readFrame();
    return true;   // readFrame пока void; позже можно вернуть статус
}

double MeasEngine::stepProcessFrame()
{
    if (!m_devices)
        return 0.0;

    // Простая сумма пикселей кадра (CCD одноканальный)
    // Позже: учёт региона, биннинга, вычет фона и т.д.
    double sum = 0.0;
    const int n = 1024;   // размер ccdBuffer
    for (int i = 0; i < n; ++i)
        sum += m_devices->ccdBuffer[i];

    return sum;
}
