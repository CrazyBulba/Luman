#include "comportindex.h"

#include <windows.h>
#include <setupapi.h>
#include <initguid.h>
#include <devguid.h>
#include <QRegularExpression>

#pragma comment(lib, "setupapi.lib")

QStringList ComPortIndex::enumerate()
{
    QStringList result;

    HDEVINFO devInfo = SetupDiGetClassDevs(&GUID_DEVCLASS_PORTS, nullptr, nullptr,
                                           DIGCF_PRESENT);
    if (devInfo == INVALID_HANDLE_VALUE)
        return result;

    SP_DEVINFO_DATA devData;
    devData.cbSize = sizeof(devData);

    for (DWORD i = 0; SetupDiEnumDeviceInfo(devInfo, i, &devData); ++i)
    {
        HKEY hKey = SetupDiOpenDevRegKey(devInfo, &devData, DICS_FLAG_GLOBAL, 0,
                                         DIREG_DEV, KEY_READ);
        if (hKey == INVALID_HANDLE_VALUE)
            continue;

        wchar_t portName[256] = {};
        DWORD size = sizeof(portName);
        DWORD type = 0;
        if (RegQueryValueExW(hKey, L"PortName", nullptr, &type,
                             reinterpret_cast<LPBYTE>(portName), &size) == ERROR_SUCCESS
            && type == REG_SZ)
        {
            result << QString::fromWCharArray(portName);
        }
        RegCloseKey(hKey);
    }

    SetupDiDestroyDeviceInfoList(devInfo);
    return result;
}

int ComPortIndex::indexOf(const QString& portName)
{
    QString wanted = portName.trimmed();
    if (wanted.isEmpty())
        return 0;

    // Accept "COM5", "com5" or plain "5"
    if (!wanted.startsWith("COM", Qt::CaseInsensitive))
        wanted = "COM" + wanted;

    const QStringList ports = enumerate();
    for (int i = 0; i < ports.size(); ++i)
    {
        if (ports[i].compare(wanted, Qt::CaseInsensitive) == 0)
            return i + 1;   // 1-based, as DevCtrl expects
    }
    return 0;
}
