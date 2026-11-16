#include "SpectralDevices.h"
#include "CCD_HS101.h"
#include <QElapsedTimer>
#include <QThread>
#include <QDebug>
#include <QSerialPort>

SpectralDevices::SpectralDevices(QObject *parent)
    : QObject(parent)
{

}

SpectralDevices::~SpectralDevices()
{

}

bool SpectralDevices::load(QStringList listDevice, HWND hwnd)
{

    qDebug() << "before:" << dm160 << ms7504;
    bool status = false;
    if (listDevice.contains("DM160"))
    {
        dm160 = new DevCtrl;
        status = dm160->loadDevice(hwnd,0,nullptr,true);
    }

    if (listDevice.contains("MS7504"))
    {
        ms7504 = new DevCtrl;
        status = ms7504->loadDevice(hwnd,0,"",true);
    }
    return status;
}

bool SpectralDevices::freeAllDevices()
{
if(dm160)
    dm160  = nullptr;
if(ms7504)
    ms7504 = nullptr;
if(hs101)
    hs101 = nullptr;

return true;
}

bool SpectralDevices::initCCD()
{
    bool status = false;
    hs101 = new CCD_HS101;
    hs101->loadDll();

    status = hs101->loadCamera();
    if (status)
        return true;

    return false;
}


