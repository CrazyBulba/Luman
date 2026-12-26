bool DeviceThread::loadFromCallerThread(const QString& comPort, HWND hwnd)
{
    if (m_kind != Kind::Mono)
    {
        emit error(QString("loadFromCallerThread: %1 is not a monochromator").arg(m_deviceName));
        return false;
    }

    for (int i = 0; i < 50 && !m_ready.loadAcquire(); ++i)
        QThread::msleep(20);

    if (!m_mono || !m_ready.loadAcquire())
    {
        emit error(QString("loadFromCallerThread: %1 not ready").arg(m_deviceName));
        return false;
    }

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

    const bool success = m_mono->loadDevice(hwnd, static_cast<uint8_t>(ordinal), m_deviceName, true);
    emit logMessage(success
                    ? QString("%1 loaded (ordinal %2)").arg(m_deviceName).arg(ordinal)
                    : QString("%1 load failed (ordinal %2)").arg(m_deviceName).arg(ordinal));
    return success;
}