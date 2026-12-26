        case DeviceCommand::Type::Read:
        {
            const QVariantMap cfg = m_mono->getSpectrDeviceCfg();
            emit settingsRead(m_deviceName, cfg);
            emit logMessage(QString("Read %1: %2 keys").arg(m_deviceName).arg(cfg.size()));
            return !cfg.isEmpty();
        }