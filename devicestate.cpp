#include "devicestate.h"

DeviceState::DeviceState(QObject *parent)
    : QObject{parent}
{
    initDefaults();
}

void DeviceState::initDefaults()
{
    m_dm160 = {
        {"CurrentWL",  620.0},
        {"Grating",    0},
        {"Filter",     0},
        {"FilterAuto", false},
        {"Shutter1",   false}
    };

    m_ms7504 = {
        {"CurrentWL",  500.0},
        {"Grating",    0},
        {"Filter",     0},
        {"FilterAuto", false},
        {"Shutter1",   false},
        {"Shutter2",   false},
        {"Slit1",      0.0},
        {"Slit2",      0.0},
        {"Mirror",     0}
    };

    m_ccd = {
        {"Exposure",   100},
        {"Gain",       0},
        {"Temperature", -70.0}
    };
}

void DeviceState::resetToDefaults()
{
    initDefaults();
}

//Handlers
//TODO: сделать один принимающий слот, а настройки переместить в QMap в котором QVariantMap!
void DeviceState::setDM160Value(const QString& key, const QVariant& value)
{
    m_dm160[key] = value;
}

void DeviceState::setMS7504Value(const QString& key, const QVariant& value)
{
    m_ms7504[key] = value;
}

void DeviceState::setHS101Value(const QString& key, const QVariant& value)
{
    m_ms7504[key] = value;
}
