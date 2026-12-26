#ifndef COMPORTINDEX_H
#define COMPORTINDEX_H

#include <QString>
#include <QStringList>

/**
 * DevCtrl.dll treats the "COM port number" as the 1-based ordinal
 * of the port in the system device enumeration (SetupAPI / Device Manager
 * order), not the number that appears in the name "COMx".
 *
 * Example: ports [COM3, COM4, COM5, COM6] → COM5 has index 3.
 */
class ComPortIndex
{
public:
    // Full list in SetupAPI enumeration order (as Device Manager shows them).
    static QStringList enumerate();

    // 1-based index of portName ("COM5" or "5") in that list, or 0 if not found.
    static int indexOf(const QString& portName);
};

#endif // COMPORTINDEX_H
