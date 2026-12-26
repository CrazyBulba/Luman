    auto connectThread = [this](DeviceThread* t) {
        connect(t, &DeviceThread::commandFinished, this, &SpectralDevices::onCommandFinished);
        connect(t, &DeviceThread::frameReady,      this, &SpectralDevices::onFrameReady);
        connect(t, &DeviceThread::settingsRead,    this, &SpectralDevices::onSettingsRead);
        connect(t, &DeviceThread::logMessage,      this, &SpectralDevices::onDeviceLog);
        connect(t, &DeviceThread::error,           this, &SpectralDevices::onDeviceError);
    };