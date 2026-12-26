signals:
    void commandFinished(quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer);
    void settingsRead(const QString& device, const QVariantMap& settings);
    void logMessage(const QString& str);
    void error(const QString& message);