// CcdCamera.cpp
#include "CCD_HS101.h"
#include <QDebug>

bool CCD_HS101::loadDll()
{
    m_lib.setFileName("psi_ccd2.dll");
    if (!m_lib.load()) {
        qWarning() << "psi_ccd2 load failed:" << m_lib.errorString();
        return false;
    }

#define RESOLVE(name) name = (name##Fn)m_lib.resolve("psiccd2_" #name)

    RESOLVE(Init);
    RESOLVE(GetDevCount);
    RESOLVE(OpenDevice);
    RESOLVE(CloseDevice);
    RESOLVE(GetLastError);
    RESOLVE(SetParameters);
    RESOLVE(GetParameters);
    RESOLVE(StartWaitMeasure);
    RESOLVE(GetData);
    RESOLVE(AbortScan);
    RESOLVE(SetCoolingOn);
    RESOLVE(SetCoolingOff);

#undef RESOLVE

    if(Init && GetDevCount && OpenDevice && CloseDevice)
        return true;

    camInfo = {};
    mcuInfo = {};

    return false;
}

bool CCD_HS101::loadCamera()
{
    loadDll();

                const char* ipCCD = "192.168.240.181";
                bool ok = Init(ipCCD);
                    qDebug() << "Init: " << ok;
                    long int err = 0;
                    err = OpenDevice(0,&mcuInfo,&camInfo);
                    qDebug() << "OpenDevice : " << err;
                    qDebug() << "Info: \n" <<
                                "wSoftMajorVer: " << mcuInfo.wFPGAMajorVer <<
                                "\nwSoftMinorVer: " << mcuInfo.wSoftMinorVer <<
                                "\nwFPGAMajorVer: " << mcuInfo.wFPGAMajorVer <<
                                "\nwFPGAMinorVer: " << mcuInfo.wFPGAMinorVer <<
                                "\nszDeviceName: " << mcuInfo.szDeviceName <<
                                "\nszSerial: " << mcuInfo.szSerial <<
                                "\ndwOSMajorVer: " << mcuInfo.dwOSMajorVer <<
                                "\ndwOSMinorVer: " << mcuInfo.dwOSMinorVer <<
                                "\ndwOSPlatform: " << mcuInfo.dwOSPlatform;

    return ok;

}

CCD_HS101::~CCD_HS101()
{
    if (deviceId >= 0)
        CloseDevice(deviceId);
    unload();
}

void CCD_HS101::unload()
{
    if (m_lib.isLoaded())
        m_lib.unload();
}
