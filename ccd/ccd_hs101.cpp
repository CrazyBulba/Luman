// CcdCamera.cpp
#include "ccd_hs101.h"
#include <QDebug>

bool CCD_HS101::loadDll()
{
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

    if(Init && GetDevCount && OpenDevice && CloseDevice)
        return true;

    camInfo = {};
    mcuInfo = {};

    return false;
}

bool CCD_HS101::loadCamera()
{
    loadDll();

   camInfo      = new TPSICameraInfoV2;
   mcuInfo      = new TPSIControllerInfoV2;
   camParam     = new TPSICameraParamsV2;
   camState     = new TPSICameraStateV2;

    const char* ipCCD = "192.168.240.181";
    bool ok = Init(ipCCD);
        qDebug() << "Init: " << ok;
        long int err = 0;
        deviceId = OpenDevice(0,mcuInfo,camInfo);
        emit logStr(QString("Open Device with ID: " + QString::number(err,10)));
        qDebug() << "OpenDevice : " << err;
        qDebug() << "Info: \n" <<
                    "wSoftMajorVer: " << mcuInfo->wFPGAMajorVer <<
                    "\nwSoftMinorVer: " << mcuInfo->wSoftMinorVer <<
                    "\nwFPGAMajorVer: " << mcuInfo->wFPGAMajorVer <<
                    "\nwFPGAMinorVer: " << mcuInfo->wFPGAMinorVer <<
                    "\nszDeviceName: " << mcuInfo->szDeviceName <<
                    "\nszSerial: " << mcuInfo->szSerial <<
                    "\ndwOSMajorVer: " << mcuInfo->dwOSMajorVer <<
                    "\ndwOSMinorVer: " << mcuInfo->dwOSMinorVer <<
                    "\ndwOSPlatform: " << mcuInfo->dwOSPlatform;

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

bool CCD_HS101::setDefaultConfig()
{
    if (deviceId < 0 || !SetRegions || !SetParameters || !SetGain || !SetOffset)
        return false;

    // Region: full width 1024, height 48, binning X=1 Y=48
    TPSICCDRegionsV2 regions{};
    TPSICCDRegionV2& reg = regions[0];
    reg.wLeft          = 0;
    reg.wTop           = 0;
    reg.wRight         = 1023;
    reg.wBottom        = 47;          // 48 pixels high
    reg.wRegionNumber  = 1;
    reg.wSUPixelWidth  = 1;           // binning X
    reg.wSUPixelHeight = 48;          // binning Y (full height collapse)

    long regCount = 1;
    if (SetRegions(deviceId, regCount, &regions) != PSI_ACK_NO_ERROR)
    {
        emit logStr("setDefaultConfig: SetRegions failed");
        return false;
    }

    // Parameters: 16 bit, soft sync, default exposure etc.
    if (!camParam)
        camParam = new TPSICameraParamsV2{};

    *camParam = {};
    camParam->lRegNum           = 1;
    camParam->lReadoutSpeed     = 0;                 // first available speed
    camParam->wBits             = PSI_CCD_DATA_16BIT;
    camParam->wSynchMode        = PSI_CCD_SYNCH_SOFT;
    camParam->wExpUnit          = PSI_CCD_UNIT_MSEK;
    camParam->wExpValue         = 100;               // 100 ms default, change as needed
    camParam->wPrevUnit         = PSI_CCD_UNIT_MKS;
    camParam->wPrevValue        = 0;
    camParam->wPostUnit         = PSI_CCD_UNIT_MKS;
    camParam->wPostValue        = 0;
    camParam->wBetweenUnit      = PSI_CCD_UNIT_MKS;
    camParam->wBetweenValue     = 0;
    camParam->wCCDStandardMode  = PSI_STANDARD_MODE_CCD_PARALLEL;
    camParam->wCCDAdvancedMode  = PSI_ADVANCED_MODE_CCD_NONE;

    if (SetParameters(deviceId, camParam) != PSI_ACK_NO_ERROR)
    {
        emit logStr("setDefaultConfig: SetParameters failed");
        return false;
    }

    // Gain and Offset
    if (SetGain(deviceId, 1.0) != PSI_ACK_NO_ERROR)
    {
        emit logStr("setDefaultConfig: SetGain failed");
        return false;
    }
    if (SetOffset(deviceId, 0.0) != PSI_ACK_NO_ERROR)
    {
        emit logStr("setDefaultConfig: SetOffset failed");
        return false;
    }

    bitsToGet = 16;
    regionToGet = 0;

    emit logStr("CCD default config applied: 1024x48, bin X1/Y48, 16bit, gain=1, offset=0");
    return true;
}

bool CCD_HS101::readFrame(uint16_t *ccdBuffer)
{
    long err = 0;
    bool status = false;

    int regCount = 1;
/*
    TPSICCDRegionV2 reg1;
    reg1.wLeft = 0;
    reg1.wTop = 0;
    reg1.wRight = 1023;
    reg1.wBottom =
    reg1.wRegionNumber;
    reg1.wSUPixelHeight;
    reg1.wSUPixelWidth;
    */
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
            for (uint16_t j = wordOffset, i = 0; j<(wordOffset+(lFrameSize/2)); j++, i++)
            {
                if (i>1023)
                {
                    break;
                }
                ccdBuffer [i] = buffer [j];

            }
        }



        // vector сам освободит память
        return true;

}
