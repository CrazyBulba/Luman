#include "spectraldevices.h"
#include "ccd_hs101.h"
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

bool SpectralDevices::load(QString deviceName, HWND hwnd)
{
    bool status = false;

    if (deviceName.contains("DM160"))
    {
        dm160 = new DevCtrl;
        status = dm160->loadDevice(hwnd,0,"./DM160.cfg",true);
        if (status)
            qDebug() << "init " << deviceName << " - " << status;
    }

    else if (deviceName.contains("MS7504"))
    {
        ms7504 = new DevCtrl;
        status = ms7504->loadDevice(hwnd,0,"./MS7504.cfg",true);
        if (status)
            qDebug() << "init " << deviceName << " - " << status;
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

bool SpectralDevices::loadAll(HWND hwnd)
{
    return 0;
}

bool SpectralDevices::readAll()
{
    emit readAllDone(dm160_settings, ms7504_settings, hs101_settings);
    return 0;
}

bool SpectralDevices::setCurrWL(QString deviceName, int wl)
{
    long shutter = 4096;
    int a = 0;
    char name [1024];
    uint8_t state;
    if (deviceName.contains("dm160"))
    {
         a = dm160->GetActiveDevice();
    }
    else if (deviceName.contains("ms7504"))
    {
         a = ms7504->GetActiveDevice();
    }

    qDebug() << "Device code: " << a;

    return 0;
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

void SpectralDevices::read_dm160()
{

}


