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
        {"CURRWL",  620.0},
        {"Grating",    0},
        {"Filter",     0},
        {"FilterAuto", false},
        {"Shutter1",   false}
    };

    m_devices["MS7504"] = {
        {"CURRWL",  500.0},
        {"CURRGR",    0},
        {"Filter",     0},
        {"FilterAuto", false},
        {"Shutter1",   false},
        {"Shutter2",   false},
        {"Slit1",      0.0},
        {"Slit2",      0.0},
        {"Mirror",     0}
    };

    m_devices["HS101"] = {
        {"Exposure",    100},
        {"Gain",        0},
        {"Temperature", -70.0}
    };
}

void DeviceState::setDevice(const QString& name, const QVariantMap& settings)
{
    m_devices[name] = settings;
    emit deviceChanged(name, settings);
}

void DeviceState::setValue(const QString& device, const QString& key, const QVariant& value)
{
    m_devices[device][key] = value;
    emit deviceChanged(device, m_devices[device]);
}

QVariantMap DeviceState::device(const QString& name) const
{
    return m_devices.value(name);
}
