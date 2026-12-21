#ifndef DEVICESTATE_H
#define DEVICESTATE_H

#include <QObject>
#include <QVariantMap>

class DeviceState : public QObject
{
    Q_OBJECT
public:
    explicit DeviceState(QObject* parent = nullptr);

    QVariantMap deviceParamCurr(const QString& name) const;
    QVariantMap deviceParamPrev(const QString& name) const;

    QMap<QString, QVariantMap> m_devices;   // "DM160", "MS7504", "CCD"
    QMap<QString, QVariantMap> m_devices_prev;   // "DM160", "MS7504", "CCD"

    void setDevice(const QString& name, const QVariantMap& settings);
    bool setValue(const QString& device, const QString& key, const QVariant& value);

    QStringList devices() const;
    void commit(const QString& device);
    void apply(const QString& device, const QVariantMap& values);

signals:
    void deviceChanged(const QString& deviceName, const QVariantMap& settings);

private:
    QString canonicalDeviceName(const QString& name) const;
    QString canonicalKey(const QString& device, const QString& key) const;
    void initDefaults();
};

#endif // DEVICESTATE_H
