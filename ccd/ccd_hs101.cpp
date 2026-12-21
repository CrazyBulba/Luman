// CcdCamera.cpp
#include "ccd_hs101.h"
#include <QDebug>
#include <QVector>

bool CCD_HS101::loadDll()
{
    if (m_loader.isLoaded())
        return true;

    if (!m_loader.load("psi_ccd2.dll"))
    {
        emit logStr(QString("psi_ccd2 load failed: %1").arg(m_loader.errorString()));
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
        emit logStr(QString("psi_ccd2: missing required symbols: %1").arg(missing));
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

    // Повторная инициализация: закрываем предыдущее соединение
    if (m_opened && CloseDevice)
    {
        CloseDevice(deviceId);
        m_opened = false;
        deviceId = -1;
    }

    allocateStructs();

    const QByteArray ip = ipAddress.toLatin1();
    const bool ok = Init(ip.constData());
    qDebug() << "Init:" << ok << "ip:" << ipAddress;
    if (!ok)
    {
        emit logStr("psi_ccd2: Init failed for " + ipAddress);
        return false;
    }

    deviceId = OpenDevice(0, mcuInfo, camInfo);
    m_opened = (deviceId >= 0);
    emit logStr(QString("Open Device with ID: %1").arg(deviceId));
    qDebug() << "OpenDevice result:" << deviceId;
    if (!m_opened)
        return false;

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
    if (!m_opened)
    {
        qWarning() << "readFrame: camera is not opened";
        return false;
    }
    if (!SetAcqMode || !StartWaitMeasure || !GetData)
        return false;

    long lFrames = 1;
    long lMode   = PSI_CCD_AMODE_LIMITED;
    long lFrameSize = 0;

    // 1. Установка режима накопления
    if (SetAcqMode(deviceId, &lFrames, &lMode) != PSI_ACK_NO_ERROR)
    {
        qWarning() << "SetAcqMode failed";
        return false;
    }

    // 2. Запуск измерения и ожидание готовности
    // Функция блокирующая: ждёт завершения экспозиции/считывания
    // и возвращает размер одного кадра в байтах.
    if (StartWaitMeasure(deviceId, &lFrames, &lFrameSize) != PSI_ACK_NO_ERROR)
    {
        qWarning() << "StartWaitMeasure failed";
        return false;
    }

    if (lFrameSize <= 0)
    {
        qWarning() << "Invalid frame size";
        return false;
    }

    // 3. Буфер под все кадры
    const long totalBytes = (lFrames * lFrameSize);
    QVector<quint16> buffer(totalBytes / 2);

    // 4. Считывание кадров
    for (long i = 0; i < lFrames; ++i)
    {
        const long wordOffset = (lFrameSize * i) / 2;
        void* pFramePtr = &buffer[wordOffset];
        void* pDataOut = pFramePtr;
        if (GetData(deviceId, i, regionToGet, bitsToGet, &pDataOut) != PSI_ACK_NO_ERROR)
        {
            qWarning() << "GetData failed for frame" << i;
            continue;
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
    if (!m_opened || !camParam || !camState || !scanParam || !regList || !motorState || !lampState)
        return s;

    if (GetParameters)
        GetParameters(deviceId, camParam, scanParam);
    if (GetCameraState)
        GetCameraState(deviceId, camState, reinterpret_cast<TMotorsState*>(motorState), &currLampCount, reinterpret_cast<TPSILampsState*>(lampState));
    if (GetRegions)
        GetRegions(deviceId, &lRegCount, reinterpret_cast<TPSICCDRegionsV2*>(regList));
    if (GetGain)
        GetGain(deviceId, &gainV);
    if (GetOffset)
        GetOffset(deviceId, &offsetV);

    s["Gain"]         = gainV;
    s["Offset"]       = offsetV;
    s["Bits"]         = camParam->wBits;
    s["ReadoutSpeed"] = camParam->lFactReadoutSpeed;
    s["Exposure"]     = camParam->wExpValue;
    s["ExpUnit"]      = camParam->wExpUnit;
    s["StandardMode"] = camParam->wCCDStandardMode;

    return s;
}
