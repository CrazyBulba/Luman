#ifndef GUIUTILS_H
#define GUIUTILS_H

#include <QString>
#include "devicethread.h"

// Helpers for widgets that reflect device state; keeps MainWindow focused on wiring.
namespace guiutils {

QString lampStyle(DeviceStatus status);
QString lampTooltip(DeviceStatus status);

} // namespace guiutils

#endif // GUIUTILS_H
