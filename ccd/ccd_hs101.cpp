// CcdCamera.cpp
#include "ccd_hs101.h"
#include <QDebug>


bool CCD_HS101::loadDll()
{
    if (m_lib.isLoaded())
        return true;

    m_lib.setFileName("psi_ccd2.dll");
    if (!m_lib.load())
    {
        emit logStr(QString("psi_ccd2 load failed: " + m_lib.errorString()));
        qWarning() << "psi_ccd2 load failed:" << m_lib.errorString();
        return false;
    }

#define RESOLVE(name) name = (name##Fn)m_lib.resolve("psiccd2_" #name)

    RESOLVE(Init);
    RESOLVE(GetDevCount);
    RESOLVE(OpenDevice);
    RESOLVE(CloseDevice);
    RESOLVE(GetLastError);
    RESOLVE(ChangeDeviceIP);
    RESOLVE(ChangeDeviceSerial);
    RESOLVE(ShutdownDeviceSoft);
    RESOLVE(SetLoggingMode);
    RESOLVE(GetDeviceLog);

    RESOLVE(GetCameraState);
    RESOLVE(SetParameters);
    RESOLVE(GetParameters);

    RESOLVE(SetGain);
    RESOLVE(GetGain);
    RESOLVE(SetOffset);
    RESOLVE(GetOffset);
    RESOLVE(SetADC);
    RESOLVE(GetADC);

    RESOLVE(GetRegions);
    RESOLVE(SetRegions);

    RESOLVE(SetCoolingOn);
    RESOLVE(SetCoolingOff);
    RESOLVE(SetFanState);

    RESOLVE(SetAcqMode);
    RESOLVE(SetAcqModeExt);
    RESOLVE(StartWaitMeasure);
    RESOLVE(AbortScan);
    RESOLVE(StopScanProcess);
    RESOLVE(GetData);
    RESOLVE(GetDataExt);
    RESOLVE(ReadPicture);
    RESOLVE(WritePicture);

    RESOLVE(CalibrateMotors);
    RESOLVE(MoveStepMotor);
    RESOLVE(SetStepMotorParams);

    RESOLVE(GetExtMotorsInfo);
    RESOLVE(GetExtMotorsState);
    RESOLVE(GetExtMotorsData);
    RESOLVE(SetExtMotorPos);
    RESOLVE(SetExtMotorsData);

    RESOLVE(SetLampParams);

    RESOLVE(GetRegister);
    RESOLVE(SetRegister);

    RESOLVE(GetIOBoardInfo);
    RESOLVE(GetIOBoardState);
    RESOLVE(GetIOBoardVoltage);
    RESOLVE(SetIOBoardVoltage);
    RESOLVE(GetIOBoardTestVoltage);
    RESOLVE(SetIOBoardTestVoltage);
    RESOLVE(SetIOBoardValve);

    #undef RESOLVE

    if (!Init || !GetDevCount || !OpenDevice || !CloseDevice ||
        !SetAcqMode || !StartWaitMeasure || !GetData ||
        !GetParameters || !GetCameraState || !GetRegions || !GetGain || !GetOffset)
    {
        emit logStr("psi_ccd2: обязательные функции не найдены");
        qWarning() << "psi_ccd2: required functions are missing";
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

bool CCD_HS101::loadCamera()
{
    if (!m_lib.isLoaded() && !loadDll())
        return false;

    // Повторная инициализация: закрываем предыдущее соединение
    if (m_opened && CloseDevice)
    {
        CloseDevice(deviceId);
        m_opened = false;
        deviceId = -1;
    }

    allocateStructs();

    const char* ipCCD = "192.168.240.181";
    bool ok = Init(ipCCD);
    qDebug() << "Init: " << ok;
    if (!ok)
    {
        emit logStr("psi_ccd2: Init failed for " + QString(ipCCD));
        return false;
    }

    deviceId = OpenDevice(0, mcuInfo, camInfo);
    m_opened = (deviceId >= 0);
    emit logStr(QString("Open Device with ID: " + QString::number(deviceId, 10)));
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

void CCD_HS101::unload()
{
    if (m_lib.isLoaded())
        m_lib.unload();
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
            qDebug() << "SetAcqMode failed:";
            return false;
        }

        // 2. Запуск измерения и ожидание готовности
        // Функция блокирующая: ждёт завершения экспозиции/считывания
        // и возвращает размер одного кадра в байтах.
        if (StartWaitMeasure(deviceId, &lFrames, &lFrameSize) != PSI_ACK_NO_ERROR)
        {
            return false;
        }

        if (lFrameSize <= 0)
        {
            qDebug() << "Invalid frame size\n";
            return false;
        }

        // 3. Буфер под все кадры
        // lFrameSize — байты. Для 16-бит данных это чётное число.
        const long totalBytes = (lFrames * lFrameSize);
        QVector <quint16> buffer(totalBytes / 2);

        // 4. Считывание кадров
        for (long i = 0; i < lFrames; ++i)
        {
            long wordOffset = (lFrameSize * i) / 2;
            void* pFramePtr = &buffer[wordOffset];

            void* pDataOut = pFramePtr;
            if (GetData(deviceId, i, regionToGet, bitsToGet, &pDataOut) != PSI_ACK_NO_ERROR)
            {
                continue;
            }


            //Вывод в консоль:
            const long samples = lFrameSize / 2;
            for (long k = 0; k < 1024 && k < samples; ++k)
            {
                ccdBuffer[k] = buffer[wordOffset + k];
            }
        }



        // vector сам освободит память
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

    s["Gain"]        = gainV;
    s["Offset"]      = offsetV;
    s["Bits"]        = camParam->wBits;
    s["ReadoutSpeed"]= camParam->lFactReadoutSpeed;
    s["Exposure"]    = camParam->wExpValue;
    s["ExpUnit"]     = camParam->wExpUnit;
    s["StandardMode"]= camParam->wCCDStandardMode;

    return s;
}
