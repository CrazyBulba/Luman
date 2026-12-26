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
    connect(dm160, &DevCtrl::logStr, this, &SpectralDevices::onDeviceLog);
    ms7504 = new DevCtrl;
    connect(ms7504, &DevCtrl::logStr, this, &SpectralDevices::onDeviceLog);
}

SpectralDevices::~SpectralDevices()
{
    freeAllDevices();
}

void SpectralDevices::onDeviceLog(const QString &str)
{
    emit writeToLog(str);
}

void SpectralDevices::setDeviceSettings(DeviceState* ptr)
{
    deviceS = ptr;
}

bool SpectralDevices::load(QString deviceName, QString comPort, HWND hwnd)
{
    emit writeToLog(QString("Load device %1 on %2...").arg(deviceName, comPort));
    bool status = false;
    bool ok = false;
    const uint port = comPort.remove("COM").toUInt(&ok);
    if (!ok || port > 255)
    {
        emit writeToLog(QString("ERROR: Invalid COM port: %1").arg(comPort));
        qWarning() << "Invalid COM port:" << comPort;
        return false;
    }

    if (deviceName.contains("DM160"))
    {
        if (!dm160)
        {
            dm160 = new DevCtrl;
            connect(dm160, &DevCtrl::logStr, this, &SpectralDevices::onDeviceLog);
        }
        status = dm160->loadDevice(hwnd, static_cast<uint8_t>(port), deviceName, true);
    }
    else if (deviceName.contains("MS7504"))
    {
        if (!ms7504)
        {
            ms7504 = new DevCtrl;
            connect(ms7504, &DevCtrl::logStr, this, &SpectralDevices::onDeviceLog);
        }
        status = ms7504->loadDevice(hwnd, static_cast<uint8_t>(port), deviceName, true);
    }
    else
    {
        emit writeToLog(QString("ERROR: Unknown device: %1").arg(deviceName));
        qWarning() << "Unknown device:" << deviceName;
        return false;
    }

    emit writeToLog(QString("Load %1: %2").arg(deviceName, status ? "OK" : "FAILED"));
    qDebug() << "init " << deviceName << " - " << status;

    return status;
}

bool SpectralDevices::freeAllDevices()
{
    emit writeToLog("Freeing all devices...");
    delete dm160;   dm160  = nullptr;
    delete ms7504;  ms7504 = nullptr;
    delete hs101;   hs101  = nullptr;
    emit writeToLog("All devices freed");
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
        emit writeToLog("ERROR: readFrame: camera is not initialized");
        qWarning() << "readFrame: camera is not initialized";
        return;
    }
    emit writeToLog("Reading CCD frame...");
    hs101->readFrame(ccdBuffer);
    emit writeToLog("CCD frame read complete");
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
    else
        emit writeToLog("ERROR: showWindow: DM160 not loaded");
}

bool SpectralDevices::initCCD()
{
    emit writeToLog("Initializing CCD (HS101)...");
    if (hs101)
    {
        delete hs101;
        hs101 = nullptr;
    }

    hs101 = new CCD_HS101;
    connect(hs101, &CCD_HS101::logStr, this, &SpectralDevices::onDeviceLog);

    if (!hs101->loadDll() || !hs101->loadCamera())
    {
        delete hs101;
        hs101 = nullptr;
        emit writeToLog("ERROR: CCD init failed");
        return false;
    }

    emit writeToLog("CCD initialized OK");
    return true;
}

void SpectralDevices::setAll(const QString& device)
{
    emit writeToLog(QString("SetAll %1...").arg(device));
    if (!deviceS)
    {
        emit writeToLog("ERROR: setAll: device settings storage is not set");
        qWarning() << "setAll: device settings storage is not set";
        return;
    }
    auto c  = deviceS->deviceParamCurr(device);
    auto p = deviceS->deviceParamPrev(device);

    if (device == "DM160" || device.contains("DM160"))
        setAll_DM160(c);
    else if (device == "MS7504" || device.contains("MS7504"))
        setAll_MS7504(c);
    else if (device == "HS101" || device.contains("HS101") || device.contains("CCD"))
        setAll_HS101(c);
    else
        emit writeToLog(QString("ERROR: setAll: unknown device %1").arg(device));

    deviceS->commit(device);
    emit writeToLog(QString("SetAll %1 complete").arg(device));
}

bool SpectralDevices::read(const QString& device)
{
    emit writeToLog(QString("Read %1...").arg(device));
    if (!deviceS)
    {
        emit writeToLog("ERROR: read: device settings storage is not set");
        qWarning() << "read: device settings storage is not set";
        return false;
    }

    bool ok = false;
    if (device == "DM160" || device.contains("DM160"))
        ok = readAll_DM160();
    else if (device == "MS7504" || device.contains("MS7504"))
        ok = readAll_MS7504();
    else if (device == "HS101" || device.contains("HS101") || device.contains("CCD"))
        ok = readAll_HS101();
    else
    {
        emit writeToLog(QString("ERROR: read: unknown device %1").arg(device));
        qWarning() << "read: unknown device" << device;
        return false;
    }
    emit writeToLog(QString("Read %1: %2").arg(device, ok ? "OK" : "FAILED"));
    return ok;
}

bool SpectralDevices::setAll_DM160(const QVariantMap& s)
{
    if (!dm160)
    {
        emit writeToLog("ERROR: setAll_DM160: device not loaded");
        return false;
    }

    emit writeToLog("DM160: setting WL/GR/FLTR/SHTR...");
    dm160->setWL(s.value("WL").toFloat(), s.value("GR").toInt(), false);

    if (s.contains("FLTR"))
        dm160->setFilter(0, s.value("FLTR").toInt());
    if (s.contains("FLTRAUTO"))
        dm160->setFilterAuto(0, s.value("FLTRAUTO").toBool());

    if (s.contains("SHTR1"))
        dm160->setShutter(0, s.value("SHTR1").toBool());

    dm160->waitForDevice(30000);
    readAll_DM160();
    emit writeToLog("DM160 setAll done");
    return true;
}

bool SpectralDevices::setAll_MS7504(const QVariantMap& s)
{
    if (!ms7504)
    {
        emit writeToLog("ERROR: setAll_MS7504: device not loaded");
        return false;
    }

    emit writeToLog("MS7504: setting WL/GR/FLTR/SHTR/slits/mirror...");
    if (s.contains("WL"))
        ms7504->setWL(s.value("WL").toFloat(), s.value("GR", 0).toInt(), false);

    if (s.contains("FLTR"))
        ms7504->setFilter(0, s.value("FLTR").toInt());
    if (s.contains("FLTRAUTO"))
        ms7504->setFilterAuto(0, s.value("FLTRAUTO").toBool());

    if (s.contains("SHTR1"))
        ms7504->setShutter(0, s.value("SHTR1").toBool());
    if (s.contains("SHTR2"))
        ms7504->setShutter(1, s.value("SHTR2").toBool());

    if (s.contains("INSLIT1"))
        ms7504->setSlitWidth(0, s.value("INSLIT1").toFloat());
    if (s.contains("OUTSLIT2"))
        ms7504->setSlitWidth(1, s.value("OUTSLIT2").toFloat());
    if (s.contains("SLT1"))
        ms7504->setSlitWidth(0, s.value("SLT1").toFloat());
    if (s.contains("SLT2"))
        ms7504->setSlitWidth(1, s.value("SLT2").toFloat());

    if (s.contains("Mirror"))
        ms7504->setMirror(0, s.value("Mirror").toInt());
    if (s.contains("CURREXIT"))
        ms7504->setMirror(0, s.value("CURREXIT").toInt());

    ms7504->waitForDevice(30000);
    readAll_MS7504();
    emit writeToLog("MS7504 setAll done");
    return true;
}

bool SpectralDevices::setAll_HS101(const QVariantMap& s)
{
    if (!hs101)
    {
        emit writeToLog("ERROR: setAll_HS101: camera not initialized");
        return false;
    }

    emit writeToLog("HS101: applying parameters from DeviceState...");

    if (s.contains("Gain"))
        hs101->setGain(s.value("Gain").toDouble());
    if (s.contains("Offset"))
        hs101->setOffset(s.value("Offset").toDouble());

    bool coolingOn = s.value("Cooling", false).toBool();
    int temp = s.value("Temperature", s.value("SensorTemp", 0)).toInt();
    if (s.contains("Cooling") || s.contains("Temperature"))
        hs101->setCooling(coolingOn, temp);

    QVariantMap curr = hs101->readCCDParam();
    if (curr.isEmpty())
    {
        emit writeToLog("ERROR: setAll_HS101: failed to read current parameters");
        return false;
    }

    TPSICameraParamsV2 params{};
    params.wExpValue         = s.value("Exposure", curr.value("Exposure", 100)).toUInt();
    params.wExpUnit          = s.value("ExpUnit", curr.value("ExpUnit", PSI_CCD_UNIT_MSEK)).toUInt();
    params.lReadoutSpeed     = s.value("ReadoutSpeed", curr.value("ReadoutSpeed", 0)).toInt();
    params.wCCDStandardMode  = s.value("StandardMode", curr.value("StandardMode", 0)).toUInt();
    params.wBits             = s.value("Bits", curr.value("Bits", PSI_CCD_DATA_16BIT)).toUInt();

    if (s.contains("Exposure") || s.contains("ReadoutSpeed") || s.contains("StandardMode") || s.contains("Bits"))
        hs101->setParameters(params);

    readAll_HS101();
    emit writeToLog("HS101 setAll done");
    return true;
}

bool SpectralDevices::readAll_DM160()
{
    if (!dm160 || !deviceS)
    {
        emit writeToLog("ERROR: readAll_DM160: device not loaded or no state");
        return false;
    }

    emit writeToLog("Reading DM160 state...");
    QVariantMap fromCamera = dm160->getSpectrDeviceCfg();

    for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
        deviceS->setValue("DM160", it.key(), it.value());

    emit writeToLog("DM160 state read OK");
    return true;
}

bool SpectralDevices::readAll_MS7504()
{
    if (!ms7504 || !deviceS)
    {
        emit writeToLog("ERROR: readAll_MS7504: device not loaded or no state");
        return false;
    }

    emit writeToLog("Reading MS7504 state...");
    QVariantMap fromCamera = ms7504->getSpectrDeviceCfg();

    for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
        deviceS->setValue("MS7504", it.key(), it.value());

    emit writeToLog("MS7504 state read OK");
    return true;
}

bool SpectralDevices::readAll_HS101()
{
    if (!hs101 || !deviceS)
    {
        emit writeToLog("ERROR: readAll_HS101: camera not initialized or no state");
        return false;
    }

    emit writeToLog("Reading HS101 (CCD) parameters...");
    QVariantMap fromCamera = hs101->readCCDParam();

    // Пустая карта = ошибка на уровне DLL (обрыв, таймаут, нет связи)
    if (fromCamera.isEmpty())
    {
        emit writeToLog("ERROR: HS101 read failed (no data / connection lost)");
        return false;
    }

    for (auto it = fromCamera.begin(); it != fromCamera.end(); ++it)
        deviceS->setValue("HS101", it.key(), it.value());

    emit writeToLog("HS101 state read OK");
    return true;
}

bool SpectralDevices::readAllDevices()
{
    emit writeToLog("Reading all devices...");
    bool ok = true;

    if (hs101)
        ok = readAll_HS101() && ok;
    else
    {
        emit writeToLog("WARNING: readAllDevices: camera is not initialized");
        qWarning() << "readAllDevices: camera is not initialized";
        ok = false;
    }

    if (dm160)
        ok = readAll_DM160() && ok;
    else
    {
        emit writeToLog("WARNING: readAllDevices: DM160 is not loaded");
        qWarning() << "readAllDevices: DM160 is not loaded";
        ok = false;
    }

    if (ms7504)
        ok = readAll_MS7504() && ok;
    else
    {
        emit writeToLog("WARNING: readAllDevices: MS7504 is not loaded");
        qWarning() << "readAllDevices: MS7504 is not loaded";
        ok = false;
    }

    emit writeToLog(QString("Read all devices: %1").arg(ok ? "OK" : "partial/failed"));
    return ok;
}
