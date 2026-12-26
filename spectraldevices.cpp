#include "spectraldevices.h"
#include <QDebug>

SpectralDevices::SpectralDevices(QObject *parent)
    : QObject(parent)
{
    m_dm160  = new DeviceThread(DeviceThread::Kind::Mono, "DM160");
    m_ms7504 = new DeviceThread(DeviceThread::Kind::Mono, "MS7504");
    m_ccd    = new DeviceThread(DeviceThread::Kind::CCD,  "HS101");

    auto connectThread = [this](DeviceThread* t) {
        connect(t, &DeviceThread::commandFinished, this, &SpectralDevices::onCommandFinished);
        connect(t, &DeviceThread::frameReady,      this, &SpectralDevices::onFrameReady);
        connect(t, &DeviceThread::settingsRead,    this, &SpectralDevices::onSettingsRead);
        connect(t, &DeviceThread::logMessage,      this, &SpectralDevices::onDeviceLog);
        connect(t, &DeviceThread::error,           this, &SpectralDevices::onDeviceError);
        connect(t, &DeviceThread::deviceHung,      this, &SpectralDevices::deviceHung);
    };

    connectThread(m_dm160);
    connectThread(m_ms7504);
    connectThread(m_ccd);
}

SpectralDevices::~SpectralDevices()
{
    shutdownThreads();
    delete m_dm160;
    delete m_ms7504;
    delete m_ccd;
    m_dm160 = m_ms7504 = m_ccd = nullptr;
}

void SpectralDevices::setDeviceSettings(DeviceState* ptr)
{
    m_state = ptr;
}

void SpectralDevices::startThreads()
{
    m_dm160->start();
    m_ms7504->start();
    m_ccd->start();
    emit writeToLog("Device threads started");
}

void SpectralDevices::shutdownThreads()
{
    if (m_dm160)  m_dm160->shutdown();
    if (m_ms7504) m_ms7504->shutdown();
    if (m_ccd)    m_ccd->shutdown();
}

DeviceThread* SpectralDevices::threadFor(const QString& device) const
{
    if (device.contains("DM160", Qt::CaseInsensitive))
        return m_dm160;
    if (device.contains("MS7504", Qt::CaseInsensitive))
        return m_ms7504;
    if (device.contains("HS101", Qt::CaseInsensitive) || device.contains("CCD", Qt::CaseInsensitive))
        return m_ccd;
    return nullptr;
}

void SpectralDevices::setAll(const QString& device)
{
    if (!m_state)
    {
        emit error("setAll: no DeviceState");
        return;
    }
    auto params = m_state->deviceParamCurr(device);
    auto* t = threadFor(device);
    if (!t)
    {
        emit error(QString("setAll: unknown device %1").arg(device));
        return;
    }
    t->enqueue(DeviceCommand::setAll(device, params));
}

void SpectralDevices::setWL(const QString& device, double wl, int grat)
{
    auto* t = threadFor(device);
    if (!t)
    {
        emit error(QString("setWL: unknown device %1").arg(device));
        return;
    }
    t->enqueue(DeviceCommand::setWL(device, wl, grat));
}

void SpectralDevices::acquire()
{
    m_ccd->enqueue(DeviceCommand::acquire("HS101"));
}

void SpectralDevices::read(const QString& device)
{
    auto* t = threadFor(device);
    if (t)
        t->enqueue(DeviceCommand::read(device));
}

void SpectralDevices::initCCD()
{
    m_ccd->enqueue(DeviceCommand::init("HS101"));
}

void SpectralDevices::abortAll()
{
    m_dm160->enqueue(DeviceCommand::abortCmd());
    m_ms7504->enqueue(DeviceCommand::abortCmd());
    m_ccd->enqueue(DeviceCommand::abortCmd());
    emit writeToLog("Abort sent to all device threads");
}

void SpectralDevices::onCommandFinished(quint64 id, bool success, const QString& description)
{
    emit commandFinished(QString(), id, success, description);
    emit writeToLog(QString("Cmd done: %1 (%2)").arg(description, success ? "OK" : "FAIL"));
}

void SpectralDevices::onFrameReady(const QVector<quint16>& buffer)
{
    const int n = qMin(buffer.size(), 1024);
    for (int i = 0; i < n; ++i)
        ccdBuffer[i] = buffer[i];
    emit frameReady(buffer);
}

void SpectralDevices::onSettingsRead(const QString& device, const QVariantMap& settings)
{
    if (!m_state)
    {
        emit error("onSettingsRead: no DeviceState");
        return;
    }
    m_state->setDevice(device, settings);
    emit writeToLog(QString("Readback %1 applied (%2 keys)").arg(device).arg(settings.size()));
}

void SpectralDevices::onDeviceLog(const QString& str)
{
    emit writeToLog(str);
}

void SpectralDevices::onDeviceError(const QString& message)
{
    emit error(message);
    emit writeToLog("ERROR: " + message);
}

void SpectralDevices::load(const QString& deviceName, const QString& comPort, HWND hwnd)
{
    auto* t = threadFor(deviceName);
    if (!t)
    {
        emit error(QString("load: unknown device %1").arg(deviceName));
        return;
    }
    t->enqueue(DeviceCommand::load(deviceName, comPort, reinterpret_cast<quintptr>(hwnd)));
}

bool SpectralDevices::freeAllDevices()
{
    abortAll();
    emit writeToLog("freeAllDevices: abort sent");
    return true;
}

bool SpectralDevices::readAllDevices()
{
    read("DM160");
    read("MS7504");
    read("HS101");
    return true;
}

void SpectralDevices::readFrame()
{
    acquire();
}

bool SpectralDevices::setCurrWL(const QString& device, int wl)
{
    setWL(device, wl);
    return true;
}

void SpectralDevices::showWindow()
{
    emit writeToLog("showWindow: not yet routed to device thread");
}
