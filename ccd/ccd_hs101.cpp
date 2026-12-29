// CcdCamera.cpp
#include <winsock2.h>
#include "ccd_hs101.h"
#include "paramconv.h"
#include <QDebug>
#include <QVector>
#include <iphlpapi.h>
#include <icmpapi.h>
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

bool CCD_HS101::isHostReachable(const QString& ip, int timeoutMs)
{
    if (ip.isEmpty())
        return false;

    const QByteArray ipBa = ip.toLatin1();
    unsigned long addr = inet_addr(ipBa.constData());
    if (addr == INADDR_NONE)
        return false;

    HANDLE hIcmp = IcmpCreateFile();
    if (hIcmp == INVALID_HANDLE_VALUE)
        return false;

    char sendData[32] = "ping";
    DWORD replySize = sizeof(ICMP_ECHO_REPLY) + sizeof(sendData);
    QByteArray replyBuf(replySize, 0);

    DWORD ret = IcmpSendEcho(
        hIcmp,
        addr,
        sendData,
        sizeof(sendData),
        nullptr,
        replyBuf.data(),
        replySize,
        static_cast<DWORD>(timeoutMs)
    );

    IcmpCloseHandle(hIcmp);
    return (ret != 0);
}

bool CCD_HS101::ensureConnected(const char* op)
{
    if (!m_opened || m_ipAddress.isEmpty())
    {
        if (op)
            log(QString("ERROR %1: camera not open").arg(op));
        return false;
    }

    if (!isHostReachable(m_ipAddress, 1000))
    {
        const QString what = op ? QString(op) : QStringLiteral("operation");
        log(QString("CCD: connection lost (%1) — %2 aborted").arg(m_ipAddress, what));
        m_opened = false;
        return false;
    }
    return true;
}

bool CCD_HS101::loadDll()
{
    if (m_loader.isLoaded())
        return true;

    if (!m_loader.load("psi_ccd2.dll"))
    {
        log(QString("psi_ccd2 load failed: %1").arg(m_loader.errorString()));
        qWarning() << "psi_ccd2 load failed:" << m_loader.errorString();
        return false;
    }

    Init                 = m_loader.required<InitFn>("psiccd2_Init");
    GetDevCount          = m_loader.required<GetDevCountFn>("psiccd2_GetDevCount");
    OpenDevice           = m_loader.required<OpenDeviceFn>("psiccd2_OpenDevice");
    CloseDevice          = m_loader.required<CloseDeviceFn>("psiccd2_CloseDevice");
    GetLastError         = m_loader.optional<GetLastErrorFn>("psiccd2_GetLastError");
    ChangeDeviceIP       = m_loader.optional<ChangeDeviceIPFn>("psiccd2_ChangeDeviceIP");
    ChangeDeviceSerial   = m_loader.optional<ChangeDeviceSerialFn>("psiccd2_ChangeDeviceSerial");
    ShutdownDeviceSoft   = m_loader.optional<ShutdownDeviceSoftFn>("psiccd2_ShutdownDeviceSoft");
    SetLoggingMode       = m_loader.optional<SetLoggingModeFn>("psiccd2_SetLoggingMode");
    GetDeviceLog         = m_loader.optional<GetDeviceLogFn>("psiccd2_GetDeviceLog");

    GetCameraState       = m_loader.required<GetCameraStateFn>("psiccd2_GetCameraState");
    SetParameters        = m_loader.optional<SetParametersFn>("psiccd2_SetParameters");
    GetParameters        = m_loader.required<GetParametersFn>("psiccd2_GetParameters");

    SetGain              = m_loader.optional<SetGainFn>("psiccd2_SetGain");
    GetGain              = m_loader.required<GetGainFn>("psiccd2_GetGain");
    SetOffset            = m_loader.optional<SetOffsetFn>("psiccd2_SetOffset");
    GetOffset            = m_loader.required<GetOffsetFn>("psiccd2_GetOffset");
    SetADC               = m_loader.optional<SetADCFn>("psiccd2_SetADC");
    GetADC               = m_loader.optional<GetADCFn>("psiccd2_GetADC");

    GetRegions           = m_loader.required<GetRegionsFn>("psiccd2_GetRegions");
    SetRegions           = m_loader.optional<SetRegionsFn>("psiccd2_SetRegions");

    SetCoolingOn         = m_loader.optional<SetCoolingOnFn>("psiccd2_SetCoolingOn");
    SetCoolingOff        = m_loader.optional<SetCoolingOffFn>("psiccd2_SetCoolingOff");
    SetFanState          = m_loader.optional<SetFanStateFn>("psiccd2_SetFanState");

    SetAcqMode           = m_loader.required<SetAcqModeFn>("psiccd2_SetAcqMode");
    SetAcqModeExt        = m_loader.optional<SetAcqModeExtFn>("psiccd2_SetAcqModeExt");
    StartWaitMeasure     = m_loader.required<StartWaitMeasureFn>("psiccd2_StartWaitMeasure");
    AbortScan            = m_loader.optional<AbortScanFn>("psiccd2_AbortScan");
    StopScanProcess      = m_loader.optional<StopScanProcessFn>("psiccd2_StopScanProcess");
    GetData              = m_loader.required<GetDataFn>("psiccd2_GetData");
    GetDataExt           = m_loader.optional<GetDataExtFn>("psiccd2_GetDataExt");
    ReadPicture          = m_loader.optional<ReadPictureFn>("psiccd2_ReadPicture");
    WritePicture         = m_loader.optional<WritePictureFn>("psiccd2_WritePicture");

    CalibrateMotors      = m_loader.optional<CalibrateMotorsFn>("psiccd2_CalibrateMotors");
    MoveStepMotor        = m_loader.optional<MoveStepMotorFn>("psiccd2_MoveStepMotor");
    SetStepMotorParams   = m_loader.optional<SetStepMotorParamsFn>("psiccd2_SetStepMotorParams");

    GetExtMotorsInfo     = m_loader.optional<GetExtMotorsInfoFn>("psiccd2_GetExtMotorsInfo");
    GetExtMotorsState    = m_loader.optional<GetExtMotorsStateFn>("psiccd2_GetExtMotorsState");
    GetExtMotorsData     = m_loader.optional<GetExtMotorsDataFn>("psiccd2_GetExtMotorsData");
    SetExtMotorPos       = m_loader.optional<SetExtMotorPosFn>("psiccd2_SetExtMotorPos");
    SetExtMotorsData     = m_loader.optional<SetExtMotorsDataFn>("psiccd2_SetExtMotorsData");

    SetLampParams        = m_loader.optional<SetLampParamsFn>("psiccd2_SetLampParams");

    GetRegister          = m_loader.optional<GetRegisterFn>("psiccd2_GetRegister");
    SetRegister          = m_loader.optional<SetRegisterFn>("psiccd2_SetRegister");

    GetIOBoardInfo       = m_loader.optional<GetIOBoardInfoFn>("psiccd2_GetIOBoardInfo");
    GetIOBoardState      = m_loader.optional<GetIOBoardStateFn>("psiccd2_GetIOBoardState");
    GetIOBoardVoltage    = m_loader.optional<GetIOBoardVoltageFn>("psiccd2_GetIOBoardVoltage");
    SetIOBoardVoltage    = m_loader.optional<SetIOBoardVoltageFn>("psiccd2_SetIOBoardVoltage");
    GetIOBoardTestVoltage = m_loader.optional<GetIOBoardTestVoltageFn>("psiccd2_GetIOBoardTestVoltage");
    SetIOBoardTestVoltage = m_loader.optional<SetIOBoardTestVoltageFn>("psiccd2_SetIOBoardTestVoltage");
    SetIOBoardValve      = m_loader.optional<SetIOBoardValveFn>("psiccd2_SetIOBoardValve");

    if (m_loader.hasMissingSymbols())
    {
        const QString missing = m_loader.missingSymbols().join(", ");
        log(QString("psi_ccd2: missing required symbols: %1").arg(missing));
        qWarning() << "psi_ccd2 missing required symbols:" << missing;
        unload();
        return false;
    }

    return true;
}

void CCD_HS101::allocateStructs()
{
    if (!camInfo)      camInfo      = new TPSICameraInfoV2();
    if (!mcuInfo)      mcuInfo      = new TPSIControllerInfoV2();
    if (!camParam)     camParam     = new TPSICameraParamsV2();
    if (!camState)     camState     = new TPSICameraStateV2();
    if (!scanParam)    scanParam    = new TPSICameraScanParamsV2();
    if (!regList)      regList      = new TPSICCDRegionV2[PSI_RGN_MAX_COUNT]();
    if (!motorState)   motorState   = new TPSIStepMotor[PSI_MAX_AMOUNT_MOTOR]();
    if (!lampState)    lampState    = new TPSILampParams[PSI_LAMP_MAX_AMOUNT]();
    lRegCount = 0;
    currLampCount = 0;
}

void CCD_HS101::freeStructs()
{
    delete camInfo;    camInfo    = nullptr;
    delete mcuInfo;    mcuInfo    = nullptr;
    delete camParam;   camParam   = nullptr;
    delete camState;   camState   = nullptr;
    delete scanParam;  scanParam  = nullptr;
    delete[] regList;    regList    = nullptr;
    delete[] motorState; motorState = nullptr;
    delete[] lampState;  lampState  = nullptr;
    lRegCount = 0;
    currLampCount = 0;
}

bool CCD_HS101::loadCamera(const QString& ipAddress)
{
    if (!m_loader.isLoaded() && !loadDll())
        return false;

    if (m_opened && CloseDevice)
    {
        CloseDevice(deviceId);
        m_opened = false;
        deviceId = -1;
    }

    allocateStructs();
    m_ipAddress = ipAddress;

    if (ipAddress.isEmpty())
    {
        log("CCD: empty IP — skipping Init");
        return false;
    }

    log(QString("CCD: checking host %1 (timeout 2s)...").arg(ipAddress));
    if (!isHostReachable(ipAddress, 2000))
    {
        log(QString("CCD: no reply from %1 — skipping Init").arg(ipAddress));
        m_opened = false;
        return false;
    }

    log(QString("CCD: host reachable, calling Init(%1)...").arg(ipAddress));
    const QByteArray ip = ipAddress.toLatin1();
    const bool ok = Init(ip.constData());
    if (!ok)
    {
        logError("CCD Init " + ipAddress, PSI_ACK_ERROR);
        return false;
    }

    deviceId = OpenDevice(0, mcuInfo, camInfo);
    m_opened = (deviceId >= 0);
    if (!m_opened)
    {
        logError("CCD OpenDevice", PSI_ACK_ERROR);
        return false;
    }

    log(QString("CCD opened, ID=%1").arg(deviceId));
    return true;
}

CCD_HS101::~CCD_HS101()
{
    if (m_opened && CloseDevice)
        CloseDevice(deviceId);
    m_opened = false;
    deviceId = -1;
    freeStructs();
    unload();
}

void CCD_HS101::resetAbi()
{
    Init = nullptr;
    GetDevCount = nullptr;
    OpenDevice = nullptr;
    CloseDevice = nullptr;
    GetLastError = nullptr;
    ChangeDeviceIP = nullptr;
    ChangeDeviceSerial = nullptr;
    ShutdownDeviceSoft = nullptr;
    SetLoggingMode = nullptr;
    GetDeviceLog = nullptr;
    GetCameraState = nullptr;
    SetParameters = nullptr;
    GetParameters = nullptr;
    SetGain = nullptr;
    GetGain = nullptr;
    SetOffset = nullptr;
    GetOffset = nullptr;
    SetADC = nullptr;
    GetADC = nullptr;
    GetRegions = nullptr;
    SetRegions = nullptr;
    SetCoolingOn = nullptr;
    SetCoolingOff = nullptr;
    SetFanState = nullptr;
    SetAcqMode = nullptr;
    SetAcqModeExt = nullptr;
    StartWaitMeasure = nullptr;
    AbortScan = nullptr;
    StopScanProcess = nullptr;
    GetData = nullptr;
    GetDataExt = nullptr;
    ReadPicture = nullptr;
    WritePicture = nullptr;
    CalibrateMotors = nullptr;
    MoveStepMotor = nullptr;
    SetStepMotorParams = nullptr;
    GetExtMotorsInfo = nullptr;
    GetExtMotorsState = nullptr;
    GetExtMotorsData = nullptr;
    SetExtMotorPos = nullptr;
    SetExtMotorsData = nullptr;
    SetLampParams = nullptr;
    GetRegister = nullptr;
    SetRegister = nullptr;
    GetIOBoardInfo = nullptr;
    GetIOBoardState = nullptr;
    GetIOBoardVoltage = nullptr;
    SetIOBoardVoltage = nullptr;
    GetIOBoardTestVoltage = nullptr;
    SetIOBoardTestVoltage = nullptr;
    SetIOBoardValve = nullptr;
}

void CCD_HS101::unload()
{
    resetAbi();
    m_loader.unload();
}

bool CCD_HS101::readFrame(uint16_t *ccdBuffer)
{
    if (!ccdBuffer)
        return false;
    if (!ensureConnected("readFrame"))
        return false;
    if (!SetAcqMode || !StartWaitMeasure || !GetData)
    {
        log("ERROR readFrame: required functions not available");
        return false;
    }

    long lFrames = 1;
    long lMode   = PSI_CCD_AMODE_LIMITED;
    long lFrameSize = 0;

    long res = SetAcqMode(deviceId, &lFrames, &lMode);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("CCD SetAcqMode", res);
        m_opened = false;
        return false;
    }

    res = StartWaitMeasure(deviceId, &lFrames, &lFrameSize);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("CCD StartWaitMeasure", res);
        m_opened = false;
        return false;
    }

    if (lFrameSize <= 0)
    {
        log("ERROR readFrame: invalid frame size");
        return false;
    }

    const long totalBytes = (lFrames * lFrameSize);
    QVector<quint16> buffer(totalBytes / 2);

    for (long i = 0; i < lFrames; ++i)
    {
        const long wordOffset = (lFrameSize * i) / 2;
        void* pFramePtr = &buffer[wordOffset];
        void* pDataOut = pFramePtr;
        res = GetData(deviceId, i, regionToGet, bitsToGet, &pDataOut);
        if (res != PSI_ACK_NO_ERROR)
        {
            logError(QString("CCD GetData frame %1").arg(i), res);
            m_opened = false;
            return false;
        }

        const long samples = lFrameSize / 2;
        for (long k = 0; k < 1024 && k < samples; ++k)
            ccdBuffer[k] = buffer[wordOffset + k];
    }

    return true;
}

QVariantMap CCD_HS101::readCCDParam()
{
    QVariantMap s;
    if (!ensureConnected("readCCDParam"))
        return s;
    if (!camParam || !camState || !scanParam)
        return s;

    // Проверяем коды возврата DLL. При обрыве они должны вернуть ошибку.
    if (GetParameters)
    {
        const long res = GetParameters(deviceId, camParam, scanParam);
        if (res != PSI_ACK_NO_ERROR)
        {
            logError("GetParameters", res);
            m_opened = false;
            return s;
        }
    }

    if (GetCameraState)
    {
        const long res = GetCameraState(deviceId, camState,
                                         reinterpret_cast<TMotorsState*>(motorState),
                                         &currLampCount,
                                         reinterpret_cast<TPSILampsState*>(lampState));
        if (res != PSI_ACK_NO_ERROR)
        {
            logError("GetCameraState", res);
            m_opened = false;
            return s;
        }
    }

    if (GetRegions && regList)
    {
        const long res = GetRegions(deviceId, &lRegCount, reinterpret_cast<TPSICCDRegionsV2*>(regList));
        if (res != PSI_ACK_NO_ERROR)
        {
            logError("GetRegions", res);
            // не фатально — продолжаем, но логируем
        }
    }

    if (GetGain)
    {
        const long res = GetGain(deviceId, &gainV);
        if (res != PSI_ACK_NO_ERROR)
            logError("GetGain", res);
    }
    if (GetOffset)
    {
        const long res = GetOffset(deviceId, &offsetV);
        if (res != PSI_ACK_NO_ERROR)
            logError("GetOffset", res);
    }

    // Если дошли сюда — основные вызовы прошли
    s["Gain"]         = gainV;
    s["Offset"]       = offsetV;
    s["Bits"]         = camParam->wBits;
    s["ReadoutSpeed"] = camParam->lFactReadoutSpeed;
    s["Exposure"]     = camParam->wExpValue;
    s["ExpUnit"]      = camParam->wExpUnit;
    s["StandardMode"] = camParam->wCCDStandardMode;
    s["CoolingState"] = camState->lCoolingState;

    // Температуры (сенсор / рядом / внутри камеры)
    s["SensorTemp"]   = camState->lSensor1Temp;   // алиас для обратной совместимости
    s["Sensor1Temp"]  = camState->lSensor1Temp;
    s["Sensor2Temp"]  = camState->lSensor2Temp;
    s["Sensor3Temp"]  = camState->lSensor3Temp;

    // Вентиляторы
    s["Fan1State"]    = camState->wFan1State;
    s["Fan2State"]    = camState->wFan2State;
    s["Fan3State"]    = camState->wFan3State;

    // Перегрев
    s["Overheat"]     = camState->wOverheat;

    return s;
}

bool CCD_HS101::readCameraState(QVariantMap& telemetry)
{
    if (!ensureConnected("readCameraState"))
        return false;
    if (!GetCameraState || !camState || !motorState || !lampState)
        return false;

    const long res = GetCameraState(deviceId, camState,
                                    reinterpret_cast<TMotorsState*>(motorState),
                                    &currLampCount,
                                    reinterpret_cast<TPSILampsState*>(lampState));
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("GetCameraState", res);
        m_opened = false;
        return false;
    }

    telemetry["CURRTEMP"]    = camState->lSensor1Temp;
    telemetry["Sensor1Temp"] = camState->lSensor1Temp;
    telemetry["Sensor2Temp"] = camState->lSensor2Temp;
    telemetry["Sensor3Temp"] = camState->lSensor3Temp;
    telemetry["Fan1State"]   = camState->wFan1State;
    telemetry["Fan2State"]   = camState->wFan2State;
    telemetry["Fan3State"]   = camState->wFan3State;
    telemetry["Overheat"]    = camState->wOverheat;
    return true;
}

bool CCD_HS101::setGain(double value)
{
    if (!ensureConnected("setGain"))
        return false;
    if (!SetGain)
    {
        log("ERROR setGain: function missing");
        return false;
    }
    log(QString("CMD setGain: %1").arg(value));
    const long res = SetGain(deviceId, value);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("setGain", res);
        m_opened = false;
        return false;
    }
    log("setGain → OK");
    return true;
}

bool CCD_HS101::setOffset(double value)
{
    if (!ensureConnected("setOffset"))
        return false;
    if (!SetOffset)
    {
        log("ERROR setOffset: function missing");
        return false;
    }
    log(QString("CMD setOffset: %1").arg(value));
    const long res = SetOffset(deviceId, value);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("setOffset", res);
        m_opened = false;
        return false;
    }
    log("setOffset → OK");
    return true;
}

bool CCD_HS101::setCooling(bool on, int temperatureC)
{
    if (!ensureConnected("setCooling"))
        return false;

    if (on)
    {
        if (!SetCoolingOn)
        {
            log("ERROR setCooling: SetCoolingOn missing");
            return false;
        }
        log(QString("CMD setCooling ON, temp=%1°C").arg(temperatureC));
        const long res = SetCoolingOn(deviceId, temperatureC);
        if (res != PSI_ACK_NO_ERROR)
        {
            logError("setCoolingOn", res);
            m_opened = false;
            return false;
        }
        log("setCoolingOn → OK");
    }
    else
    {
        if (!SetCoolingOff)
        {
            log("ERROR setCooling: SetCoolingOff missing");
            return false;
        }
        log("CMD setCooling OFF");
        const long res = SetCoolingOff(deviceId);
        if (res != PSI_ACK_NO_ERROR)
        {
            logError("setCoolingOff", res);
            m_opened = false;
            return false;
        }
        log("setCoolingOff → OK");
    }
    return true;
}

bool CCD_HS101::applySettings(const QVariantMap& settings)
{
    if (!ensureConnected("applySettings"))
        return false;
    if (!GetParameters || !camParam || !scanParam)
    {
        log("ERROR applySettings: required functions not available");
        return false;
    }

    const long res = GetParameters(deviceId, camParam, scanParam);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("GetParameters", res);
        m_opened = false;
        return false;
    }

    if (settings.contains("Exposure") && settings.contains("ExpUnit"))
    {
        const double value = settings.value("Exposure").toDouble();
        const int unit = settings.value("ExpUnit").toInt();
        const paramconv::TimeValue t = paramconv::normalizeTime(value, unit);
        if (!t.ok)
        {
            log(QString("ERROR applySettings: exposure %1 (unit %2) does not fit into 0..65535").arg(value).arg(unit));
            return false;
        }
        if (t.rounded)
            log(QString("WARNING applySettings: exposure %1 (unit %2) rounded to %3 (unit %4)")
                    .arg(value).arg(unit).arg(t.value).arg(t.unit));
        camParam->wExpValue = t.value;
        camParam->wExpUnit = t.unit;
    }

    if (settings.contains("Bits"))
        camParam->wBits = static_cast<uint16_t>(settings.value("Bits").toUInt());

    return setParameters(*camParam);
}

bool CCD_HS101::setParameters(const TPSICameraParamsV2& params)
{
    if (!ensureConnected("setParameters"))
        return false;
    if (!SetParameters)
    {
        log("ERROR setParameters: function missing");
        return false;
    }
    log("CMD setParameters (exposure/speed/mode...)");
    const long res = SetParameters(deviceId, params);
    if (res != PSI_ACK_NO_ERROR)
    {
        logError("setParameters", res);
        m_opened = false;
        return false;
    }
    log("setParameters → OK");
    return true;
}
