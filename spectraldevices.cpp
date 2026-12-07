#include "spectraldevices.h"
#include "ccd/ccd_hs101.h"
#include <QElapsedTimer>
#include <QThread>
#include <QDebug>
#include <QSerialPort>

SpectralDevices::SpectralDevices(QObject *parent)
    : QObject(parent)
{
dm160 = new DevCtrl;
connect(dm160, &DevCtrl::logStr, this,&SpectralDevices::writeToLog);
ms7504 = new DevCtrl;
connect(ms7504, &DevCtrl::logStr, this,&SpectralDevices::writeToLog);
}

SpectralDevices::~SpectralDevices()
{
    freeAllDevices();
}

bool SpectralDevices::load(QString deviceName, QString comPort, HWND hwnd)
{
    bool status = false;
    uint8_t port = 0;
    port = comPort.remove("COM").toInt(nullptr,10);
    //QString cfgPath = "D:\\Develop\\build\\Luman\\Debug\\debug\\" + deviceName + ".cfg";
    if (deviceName.contains("DM160"))
    {
        status = dm160->loadDevice(hwnd,port,deviceName,true);
    }

    else if (deviceName.contains("MS7504"))
    {
        status = ms7504->loadDevice(hwnd,port,deviceName,true);
    }

    qDebug() << "init " << deviceName << " - " << status;

    return status;
}

bool SpectralDevices::freeAllDevices()
{
    delete dm160;   dm160  = nullptr;
    delete ms7504;  ms7504 = nullptr;
    delete hs101;   hs101  = nullptr;
    return true;
}

bool SpectralDevices::loadAll(HWND hwnd)
{
    return 0;
}

bool SpectralDevices::readAll()
{
    return 0;
}

void SpectralDevices::readFrame()
{
    hs101->readFrame(ccdBuffer);
}

bool SpectralDevices::setCurrWL(QString deviceName, int wl)
{
    bool ok = false;
    unsigned long id = 0;
    long snumber = 0;
    int a = -1;
    char name [1024] = {0};
    ulong devid = 0;
    uint8_t state;
    if (deviceName.contains("dm160"))
    {
        a = dm160->GetActiveDevice();
        qDebug() << "Device type id: " << a;
        ok = dm160->GetDeviceInfo(name,&id);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Device id: " << id;
        }
        else
        {
            uint8_t err = dm160->GetDeviceError();
            qDebug() << "Error: " << err;
        }

        ok = dm160->GetConfigInfo(name,&snumber);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Serial Number: " << snumber;
        }
        else
        {
            uint8_t err = dm160->GetDeviceError();
            qDebug() << "Error: " << err;
        }
    }
    else if (deviceName.contains("ms7504"))
    {
        a = ms7504->GetActiveDevice();
        qDebug() << "Device type id: " << a;
        ok = ms7504->GetDeviceInfo(name,&id);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Device id: " << id;
        }
        else
        {
            uint8_t err = ms7504->GetDeviceError();
            qDebug() << "Error: " << err;
        }

        ok = ms7504->GetConfigInfo(name,&snumber);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Serial Number: " << snumber;
        }
        else
        {
            uint8_t err = ms7504->GetDeviceError();
            qDebug() << "Error: " << err;
        }
    }



    return 0;
}

void SpectralDevices::showWindow()
{
    if (dm160)
    {
        dm160->ShowDeviceWindowEx(0);
    }
    else
        return;
}

bool SpectralDevices::initCCD()
{
    bool status = false;
    hs101 = new CCD_HS101;
    hs101->loadDll();
    connect(hs101, &CCD_HS101::logStr, this,&SpectralDevices::writeToLog);

    status = hs101->loadCamera();
    if (status)
        return true;

    return false;
}

void SpectralDevices::setAll(const QString& device, const QVariantMap& s, const QVariantMap& p)
{
    if (device == "DM160" || device.contains("DM160"))
            setAll_DM160(s);
}

bool SpectralDevices::setAll_DM160(const QVariantMap& s)
{
    //dm160->SetWaveLength(s("CURRGR"), s("CURRWR"), false);
        dm160->setWL(s.value("WL").toFloat(),s.value("GR").toInt(),false);
    return true;
}

void SpectralDevices::read_dm160()
{

}
