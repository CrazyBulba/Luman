private slots:
    void onCommandFinished(quint64 id, bool success, const QString& description);
    void onFrameReady(const QVector<quint16>& buffer);
    void onSettingsRead(const QString& device, const QVariantMap& settings);
    void onDeviceLog(const QString& str);
    void onDeviceError(const QString& message);