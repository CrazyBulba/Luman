#ifndef DEVICESTATE_H
#define DEVICESTATE_H

#include <QObject>
#include <QVariantMap>

class DeviceState : public QObject
{
    Q_OBJECT
public:
    explicit DeviceState(QObject *parent = nullptr);

    // Доступ к состоянию
    QVariantMap dm160() const { return m_dm160; }
    QVariantMap ms7504() const { return m_ms7504; }
    QVariantMap ccd() const { return m_ccd; }

    // Обновление из GUI
    void setDM160(const QVariantMap& settings);
    void setMS7504(const QVariantMap& settings);
    void setHS101(const QVariantMap& settings);

    // Обновление отдельных полей (удобно)
    void setDM160Value (const QString& key, const QVariant& value);
    void setMS7504Value (const QString& key, const QVariant& value);
    void setHS101Value (const QString& key, const QVariant& value);

    // Сброс к значениям по умолчанию
    void resetToDefaults();

signals:
    void dm160Changed(const QVariantMap& settings);
    void ms7504Changed(const QVariantMap& settings);
    void ccdChanged(const QVariantMap& settings);

private:
    QVariantMap m_dm160;
    QVariantMap m_ms7504;
    QVariantMap m_ccd;

    void initDefaults();

};

#endif // DEVICESTATE_H
