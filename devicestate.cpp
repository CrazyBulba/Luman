#include "devicestate.h"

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
            {"Exposure",        100},
            {"Gain",            0.0},
            {"Offset",          0},
            {"Bits",            16},
            {"ReadoutSpeed",    16},
            {"ExpUnit",         16},
            {"StandardMode",    16},
            {"Temperature",     -70.0}
    };
    m_devices_prev = m_devices;
}

void DeviceState::setDevice(const QString& name, const QVariantMap& settings)
{
    m_devices[name] = settings;
    emit deviceChanged(name, settings);
}

void DeviceState::setValue(const QString& device, const QString& key, const QVariant& value)
{
    if (!m_devices.contains(device) || !m_devices[device].contains(key))
        return;

    m_devices[device][key] = value;
    emit deviceChanged(device, m_devices[device]);
}

QVariantMap DeviceState::deviceParamCurr(const QString& name) const
{
    return m_devices.value(name);
}
QVariantMap DeviceState::deviceParamPrev(const QString& name) const
{
    return m_devices_prev.value(name);
}

void DeviceState::commit(const QString& device)
{
    m_devices_prev[device] = m_devices[device];
}

void DeviceState::apply(const QString& device, const QVariantMap& values)
{
    m_devices[device] = values;
}
