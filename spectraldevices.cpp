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

void SpectralDevices::setDeviceSettings(DeviceState* ptr)
{
    deviceS = ptr;
}

bool SpectralDevices::load(QString deviceName, QString comPort, HWND hwnd)
{
    bool status = false;
    bool ok = false;
    const uint port = comPort.remove("COM").toUInt(&ok);
    if (!ok || port > 255)
    {
        qWarning() << "Invalid COM port:" << comPort;
        return false;
    }

    if (deviceName.contains("DM160"))
    {
        if (!dm160)
        {
            dm160 = new DevCtrl;
            connect(dm160, &DevCtrl::logStr, this, &SpectralDevices::writeToLog);
        }
        status = dm160->loadDevice(hwnd, static_cast<uint8_t>(port), deviceName, true);
    }
    else if (deviceName.contains("MS7504"))
    {
        if (!ms7504)
        {
            ms7504 = new DevCtrl;
            connect(ms7504, &DevCtrl::logStr, this, &SpectralDevices::writeToLog);
        }
        status = ms7504->loadDevice(hwnd, static_cast<uint8_t>(port), deviceName, true);
    }
    else
    {
        qWarning() << "Unknown device:" << deviceName;
        return false;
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
    if (!hs101)
    {
        qWarning() << "readFrame: camera is not initialized";
        return;
    }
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
        if (!dm160)
            return false;
        a = dm160->getActiveDevice();
        qDebug() << "Device type id: " << a;
        ok = dm160->getDeviceInfo(name, &id);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Device id: " << id;
        }
        else
        {
            uint8_t err = dm160->getDeviceError();
            qDebug() << "Error: " << err;
        }

        ok = dm160->getConfigInfo(name, &snumber);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Serial Number: " << snumber;
        }
        else
        {
            uint8_t err = dm160->getDeviceError();
            qDebug() << "Error: " << err;
        }
    }
    else if (deviceName.contains("ms7504"))
    {
        if (!ms7504)
            return false;
        a = ms7504->getActiveDevice();
        qDebug() << "Device type id: " << a;
        ok = ms7504->getDeviceInfo(name, &id);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Device id: " << id;
        }
        else
        {
            uint8_t err = ms7504->getDeviceError();
            qDebug() << "Error: " << err;
        }

        ok = ms7504->getConfigInfo(name, &snumber);
        if (ok)
        {
            qDebug() << "Device name: " << name << "; Serial Number: " << snumber;
        }
        else
        {
            uint8_t err = ms7504->getDeviceError();
            qDebug() << "Error: " << err;
        }
    }
    return 0;
}

void SpectralDevices::showWindow()
{
    if (dm160)
        dm160->showDeviceWindowEx(0);
}

bool SpectralDevices::initCCD()
{
    // Повторная инициализация: освобождаем предыдущий экземпляр камеры
    if (hs101)
    {
        delete hs101;
        hs101 = nullptr;
    }

    hs101 = new CCD_HS101;
    connect(hs101, &CCD_HS101::logStr, this, &SpectralDevices::writeToLog);

    if (!hs101->loadDll() || !hs101->loadCamera())
    {
        delete hs101;
        hs101 = nullptr;
        return false;
    }

    return true;
}

void SpectralDevices::setAll(const QString& device)
{
    if (!deviceS)
    {
        qWarning() << "setAll: device settings storage is not set";
        return;
    }
    auto c  = deviceS->deviceParamCurr(device);
    auto p = deviceS->deviceParamPrev(device);

    // todo: добавить метод сравнялка

    if (device == "DM160" || device.contains("DM160"))
        setAll_DM160(c);
    else if (device == "MS7504" || device.contains("MS7504"))
        setAll_MS7504(c);
    // todo: HS101 пока не реализован

    deviceS->commit(device);
}

bool SpectralDevices::read(const QString& device)
{
    if (!deviceS)
    {
        qWarning() << "read: device settings storage is not set";
        return false;
    }

    if (device == "DM160" || device.contains("DM160"))
        return readAll_DM160();
    else if (device == "MS7504" || device.contains("MS7504"))
        return readAll_MS7504();
    else if (device == "HS101" || device.contains("HS101") || device.contains("CCD"))
        return readAll_HS101();
    else
    {
        qWarning() << "read: unknown device" << device;
        return false;
    }
}

bool SpectralDevices::setAll_DM160(const QVariantMap& s)
{
    if (!dm160)
        return false;

    // Длина волны + решётка (аналогия существующего примера)
    dm160->setWL(s.value("WL").toFloat(), s.value("GR").toInt(), false);

    // Фильтр
    if (s.contains("FLTR"))
        dm160->setFilter(0, s.value("FLTR").toInt());
    if (s.contains("FLTRAUTO"))
        dm160->setFilterAuto(0, s.value("FLTRAUTO").toBool());

    // Затвор
    if (s.contains("SHTR1"))
        dm160->setShutter(0, s.value("SHTR1").toBool());

    dm160->waitForDevice(30000);
    readAll_DM160();  // readback actual state (incl. auto-changed GR/FLTR) into DeviceState
    return true;
}

bool SpectralDevices::setAll_MS7504(const QVariantMap& s)
{
    if (!ms7504)
        return false;

    // Длина волны + решётка (если есть GR)
    if (s.contains("WL"))
        ms7504->setWL(s.value("WL").toFloat(), s.value("GR", 0).toInt(), false);

    // Фильтр
    if (s.contains("FLTR"))
        ms7504->setFilter(0, s.value("FLTR").toInt());
    if (s.contains("FLTRAUTO"))
        ms7504->setFilterAuto(0, s.value("FLTRAUTO").toBool());

    // Затворы
    if (s.contains("SHTR1"))
        ms7504->setShutter(0, s.value("SHTR1").toBool());
    if (s.contains("SHTR2"))
        ms7504->setShutter(1, s.value("SHTR2").toBool());

    // Щели (ключи из UI: INSLIT1 / OUTSLIT2)
    if (s.contains("INSLIT1"))
        ms7504->setSlitWidth(0, s.value("INSLIT1").toFloat());
    if (s.contains("OUTSLIT2"))
        ms7504->setSlitWidth(1, s.value("OUTSLIT2").toFloat());
    // фолбэк на старые ключи
    if (s.contains("SLT1"))
        ms7504->setSlitWidth(0, s.value("SLT1").toFloat());
    if (s.contains("SLT2"))
        ms7504->setSlitWidth(1, s.value("SLT2").toFloat());

    // Зеркало / exit
    if (s.contains("Mirror"))
        ms7504->setMirror(0, s.value("Mirror").toInt());
    if (s.contains("CURREXIT"))
        ms7504->setMirror(0, s.value("CURREXIT").toInt());

    // SYNC — пока как флаг состояния (если нужен отдельный вызов — уточнить по документации DLL)
    // if (s.contains("SYNC")) { ... }

    ms7504->waitForDevice(30000);
    readAll_MS7504();  // readback actual state into DeviceState
    return true;
}

bool SpectralDevices::readAll_DM160()
{
    if (!dm160 || !deviceS)
        return false;

    QVariantMap fromCamera = dm160->getSpectrDeviceCfg();

    // пишем только то, что пришло
    for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
        deviceS->setValue("DM160", it.key(), it.value());

    return true;
}

bool SpectralDevices::readAll_MS7504()
{
    if (!ms7504 || !deviceS)
        return false;

    QVariantMap fromCamera = ms7504->getSpectrDeviceCfg();

    // пишем только то, что пришло и что есть в конечной структуре
    for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
        deviceS->setValue("MS7504", it.key(), it.value());

    return true;
}

bool SpectralDevices::readAll_HS101()
{
    if (!hs101 || !deviceS)
        return false;

    QVariantMap fromCamera = hs101->readCCDParam();

        // пишем только то, что пришло
        for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
            deviceS->setValue("HS101", it.key(), it.value());

    return true;
}

bool SpectralDevices::readAllDevices()
{
    bool ok = true;

    if (hs101)
        ok = readAll_HS101() && ok;
    else
    {
        qWarning() << "readAllDevices: camera is not initialized";
        ok = false;
    }

    if (dm160)
        ok = readAll_DM160() && ok;
    else
    {
        qWarning() << "readAllDevices: DM160 is not loaded";
        ok = false;
    }

    if (ms7504)
        ok = readAll_MS7504() && ok;
    else
    {
        qWarning() << "readAllDevices: MS7504 is not loaded";
        ok = false;
    }

    return ok;
}
