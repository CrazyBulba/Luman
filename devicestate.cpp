#include "devicestate.h"
#include "ccd/ccd_constants.h"

#include <QDebug>

DeviceState::DeviceState(QObject *parent)
    : QObject{parent}
{
    initDefaults();
}

// DeviceState.cpp
void DeviceState::initDefaults()
{
    m_devices["DM160"] = {
        {"WL",  620.0},
        {"GR",    0},
        {"FLTR",     0},
        {"FLTRAUTO", false},
        {"SHTR1",   false}
    };

    m_devices["MS7504"] = {
        {"WL",  500.0},         // Wavelength
        {"GR",    0},           // Grating (if used)
        {"FLTR",     0},          // Filter
        {"FLTRAUTO", false},
        {"SHTR1",   false},
        {"SHTR2",   false},
        {"INSLIT1",  0.0},       // from UI MS_CFG_INSLIT1
        {"OUTSLIT2", 0.0},       // from UI MS_CFG_OUTSLIT2
        {"Mirror",     0},
        {"CURREXIT",  0},       // thas mirror direction
        {"SYNC",      false}    // get from ccd device
    };

    m_devices["HS101"] =
    {
            {"Exposure",      100},
            {"Gain",          0.0},
            {"Offset",        0},
            {"Bits",          PSI_CCD_DATA_16BIT},
            {"ReadoutSpeed",  16},
            {"ExpUnit",       PSI_CCD_UNIT_MSEK},
            {"StandardMode",  PSI_STANDARD_MODE_CCD_PARALLEL},
            {"Temperature",  -70.0},
            // UI-exposed keys (CCD1_CFG_*)
            {"AVERAGES",      1},
            {"BINNING",       1},
            {"COOLING",       false},
            {"CURRTEMP",      0.0},
            {"READOUT",       0},
            {"READOUTMODE",   0},
            {"TEMP",        -70.0}
    };
    m_devices_prev = m_devices;
}

QString DeviceState::canonicalDeviceName(const QString& name) const
{
    const QString trimmed = name.trimmed();
    if (m_devices.contains(trimmed))
        return trimmed;

    const QString upper = trimmed.toUpper();
    if (upper == "CCD" || upper == "HS101" || upper == "CCD1")
        return QStringLiteral("HS101");

    for (auto it = m_devices.constBegin(); it != m_devices.constEnd(); ++it) {
        if (it.key().compare(trimmed, Qt::CaseInsensitive) == 0)
            return it.key();
    }
    return trimmed;
}

QString DeviceState::canonicalKey(const QString& device, const QString& key) const
{
    auto itDev = m_devices.constFind(device);
    if (itDev == m_devices.constEnd())
        return key;

    const QVariantMap& map = itDev.value();
    if (map.contains(key))
        return key;

    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        if (it.key().compare(key, Qt::CaseInsensitive) == 0)
            return it.key();
    }
    return key;
}

void DeviceState::setDevice(const QString& name, const QVariantMap& settings)
{
    const QString dev = canonicalDeviceName(name);
    m_devices[dev] = settings;
    emit deviceChanged(dev, settings);
}

bool DeviceState::setValue(const QString& device, const QString& key, const QVariant& value)
{
    const QString dev = canonicalDeviceName(device);
    if (!m_devices.contains(dev)) {
        qWarning() << "DeviceState::setValue: unknown device" << device;
        return false;
    }

    const QString canonical = canonicalKey(dev, key);
    QVariantMap& map = m_devices[dev];
    if (!map.contains(canonical)) {
        // Accept unknown keys so UI/readback data is not silently lost, but warn.
        qWarning() << "DeviceState::setValue: new key for" << dev << ":" << key << "(stored as" << canonical << ")";
    }

    map[canonical] = value;
    emit deviceChanged(dev, map);
    return true;
}

QVariantMap DeviceState::deviceParamCurr(const QString& name) const
{
    return m_devices.value(canonicalDeviceName(name));
}
QVariantMap DeviceState::deviceParamPrev(const QString& name) const
{
    return m_devices_prev.value(canonicalDeviceName(name));
}

void DeviceState::commit(const QString& device)
{
    const QString dev = canonicalDeviceName(device);
    if (!m_devices.contains(dev))
        return;
    m_devices_prev[dev] = m_devices[dev];
}

void DeviceState::apply(const QString& device, const QVariantMap& values)
{
    const QString dev = canonicalDeviceName(device);
    m_devices[dev] = values;
}
