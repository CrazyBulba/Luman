#include "guiutils.h"

namespace guiutils {

QString lampStyle(DeviceStatus status)
{
    switch (status) {
    case DeviceStatus::NotInit: return QStringLiteral("background-color: #9e9e9e; border-radius: 8px;");
    case DeviceStatus::Ready:   return QStringLiteral("background-color: #2ecc71; border-radius: 8px;");
    case DeviceStatus::Busy:    return QStringLiteral("background-color: #f1c40f; border-radius: 8px;");
    case DeviceStatus::Hung:    return QStringLiteral("background-color: #e74c3c; border-radius: 8px;");
    case DeviceStatus::Lost:    return QStringLiteral("background-color: #e67e22; border-radius: 8px;");
    }
    return QString();
}

QString lampTooltip(DeviceStatus status)
{
    switch (status) {
    case DeviceStatus::NotInit: return QStringLiteral("Not initialized");
    case DeviceStatus::Ready:   return QStringLiteral("Ready");
    case DeviceStatus::Busy:    return QStringLiteral("Busy");
    case DeviceStatus::Hung:    return QStringLiteral("Not responding, run init");
    case DeviceStatus::Lost:    return QStringLiteral("Connection lost, check the cable, then run init");
    }
    return QString();
}

} // namespace guiutils
