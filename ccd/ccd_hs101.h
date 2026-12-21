#ifndef CCD_HS101_H
#define CCD_HS101_H

#pragma once
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <windows.h>

#include "ccd_constants.h"
#include "ccd_errors.h"
#include "ccd_structures.h"
#include "dllresolve.h"

class CCD_HS101 : public QObject
{
    Q_OBJECT
public:
    CCD_HS101() = default;
    ~CCD_HS101();

    bool loadDll();
    bool loadCamera(const QString& ipAddress = QStringLiteral("192.168.240.181"));
    void unload();

    bool isOpen() const { return m_opened; }
    bool readFrame(uint16_t *ccdBuffer);
    QVariantMap readCCDParam();

signals:
    void logStr(const QString &str);

private:
    void log(const QString& msg) { emit logStr(msg); }
    void logError(const QString& context) {
        QString errStr;
        if (GetLastError)
            errStr = QString::fromLocal8Bit(GetLastError());
        if (errStr.isEmpty())
            errStr = "unknown";
        log(QString("%1 → FAIL (%2)").arg(context, errStr));
    }

    // ===== ABI function types =====
    using InitFn                 = bool     (__stdcall *)(const char* ipAddress);
    using GetDevCountFn          = long     (__stdcall *)(long* devCount);
    using OpenDeviceFn           = long     (__stdcall *)(long devNum, TPSIControllerInfoV2* ctrl, TPSICameraInfoV2* cam);
    using CloseDeviceFn          = bool     (__stdcall *)(long id);
    using GetLastErrorFn         = const char* (__stdcall *)();
    using ChangeDeviceIPFn       = long     (__stdcall *)(long id, const char* ip);
    using ChangeDeviceSerialFn   = long     (__stdcall *)(long id, const char* serial);
    using ShutdownDeviceSoftFn   = long     (__stdcall *)(long id);
    using SetLoggingModeFn       = long     (__stdcall *)(long id, long mode);
    using GetDeviceLogFn         = long     (__stdcall *)(long id, char* buffer, long size);

    using GetCameraStateFn       = long     (__stdcall *)(long id, TPSICameraStateV2* cameraState,
                                                          TMotorsState* motorsState, uint16_t* currLampCount,
                                                          TPSILampsState* lampsState);
    using SetParametersFn        = long     (__stdcall *)(long id, TPSICameraParamsV2* params);
    using GetParametersFn        = long     (__stdcall *)(long id, TPSICameraParamsV2* camParams,
                                                          TPSICameraScanParamsV2* camScanParams);

    using SetGainFn              = long     (__stdcall *)(long id, double value);
    using GetGainFn              = long     (__stdcall *)(long id, double* value);
    using SetOffsetFn            = long     (__stdcall *)(long id, double value);
    using GetOffsetFn            = long     (__stdcall *)(long id, double* value);
    using SetADCFn               = long     (__stdcall *)(long id, double gain, double offset);
    using GetADCFn               = long     (__stdcall *)(long id, double* gain, double* offset);

    using GetRegionsFn           = long     (__stdcall *)(long id, long* regCount, TPSICCDRegionsV2* regions);
    using SetRegionsFn           = long     (__stdcall *)(long id, long regCount, TPSICCDRegionsV2* regions);

    using SetCoolingOnFn         = long     (__stdcall *)(long id, long temp);
    using SetCoolingOffFn        = long     (__stdcall *)(long id);
    using SetFanStateFn          = long     (__stdcall *)(long id, long fanNum, long state);

    using SetAcqModeFn           = long     (__stdcall *)(long id, long* framesToRead, long* mode);
    using SetAcqModeExtFn        = long     (__stdcall *)(long id, long* framesToRead, long* adrWriteSDRAM,
                                                          uint16_t* mode, uint16_t* selControlAUX,
                                                          uint16_t* stateAUX, uint16_t* paralelStartScan,
                                                          uint8_t* countSkipExtSynch);
    using StartWaitMeasureFn     = long     (__stdcall *)(long id, long* framesToRead, long* frameSize);
    using AbortScanFn            = long     (__stdcall *)(long id);
    using StopScanProcessFn      = long     (__stdcall *)(long id);
    using GetDataFn              = long     (__stdcall *)(long id, long frame, long region, uint16_t bits, void** data);
    using GetDataExtFn           = long     (__stdcall *)(long id, long frame, long readSDRAMBaseAddr,
                                                          uint16_t region, uint16_t bits, void** data);
    using ReadPictureFn          = long     (__stdcall *)(long id, void* buffer, long size);
    using WritePictureFn         = long     (__stdcall *)(long id, void* buffer, long size);

    using CalibrateMotorsFn      = long     (__stdcall *)(long id);
    using MoveStepMotorFn        = long     (__stdcall *)(long id, long motorNum, long direction, long steps);
    using SetStepMotorParamsFn   = long     (__stdcall *)(long id, long motorNum, TPSIStepMotor* params);

    using GetExtMotorsInfoFn     = long     (__stdcall *)(long id, TExtMotorsInfo* info);
    using GetExtMotorsStateFn    = long     (__stdcall *)(long id, TExtMotorsState* state);
    using GetExtMotorsDataFn     = long     (__stdcall *)(long id, void* data, long size);
    using SetExtMotorPosFn       = long     (__stdcall *)(long id, long motorNum, long position);
    using SetExtMotorsDataFn     = long     (__stdcall *)(long id, void* data, long size);

    using SetLampParamsFn        = long     (__stdcall *)(long id, long lampNum, TPSILampParams* params);

    using GetRegisterFn          = long     (__stdcall *)(long id, TPSIRegisterParams* reg);
    using SetRegisterFn          = long     (__stdcall *)(long id, TPSIRegisterParams* reg);

    using GetIOBoardInfoFn       = long     (__stdcall *)(long id, TPSI_MFC_Info* info);
    using GetIOBoardStateFn      = long     (__stdcall *)(long id, TPSI_MFC_State* state);
    using GetIOBoardVoltageFn    = long     (__stdcall *)(long id, long channel, int32_t* voltage);
    using SetIOBoardVoltageFn    = long     (__stdcall *)(long id, long channel, int32_t voltage);
    using GetIOBoardTestVoltageFn= long     (__stdcall *)(long id, long channel, int32_t* voltage);
    using SetIOBoardTestVoltageFn= long     (__stdcall *)(long id, long channel, int32_t voltage);
    using SetIOBoardValveFn      = long     (__stdcall *)(long id, long valve, long state);

    // ===== Resolved function pointers (private ABI) =====
    InitFn                 Init                 = nullptr;
    GetDevCountFn          GetDevCount          = nullptr;
    OpenDeviceFn           OpenDevice           = nullptr;
    CloseDeviceFn          CloseDevice          = nullptr;
    GetLastErrorFn         GetLastError         = nullptr;
    ChangeDeviceIPFn       ChangeDeviceIP       = nullptr;
    ChangeDeviceSerialFn   ChangeDeviceSerial   = nullptr;
    ShutdownDeviceSoftFn   ShutdownDeviceSoft   = nullptr;
    SetLoggingModeFn       SetLoggingMode       = nullptr;
    GetDeviceLogFn         GetDeviceLog         = nullptr;

    GetCameraStateFn       GetCameraState       = nullptr;
    SetParametersFn        SetParameters        = nullptr;
    GetParametersFn        GetParameters        = nullptr;

    SetGainFn              SetGain              = nullptr;
    GetGainFn              GetGain              = nullptr;
    SetOffsetFn            SetOffset            = nullptr;
    GetOffsetFn            GetOffset            = nullptr;
    SetADCFn               SetADC               = nullptr;
    GetADCFn               GetADC               = nullptr;

    GetRegionsFn           GetRegions           = nullptr;
    SetRegionsFn           SetRegions           = nullptr;

    SetCoolingOnFn         SetCoolingOn         = nullptr;
    SetCoolingOffFn        SetCoolingOff        = nullptr;
    SetFanStateFn          SetFanState          = nullptr;

    SetAcqModeFn           SetAcqMode           = nullptr;
    SetAcqModeExtFn        SetAcqModeExt        = nullptr;
    StartWaitMeasureFn     StartWaitMeasure     = nullptr;
    AbortScanFn            AbortScan            = nullptr;
    StopScanProcessFn      StopScanProcess      = nullptr;
    GetDataFn              GetData              = nullptr;
    GetDataExtFn           GetDataExt           = nullptr;
    ReadPictureFn          ReadPicture          = nullptr;
    WritePictureFn         WritePicture         = nullptr;

    CalibrateMotorsFn      CalibrateMotors      = nullptr;
    MoveStepMotorFn        MoveStepMotor        = nullptr;
    SetStepMotorParamsFn   SetStepMotorParams   = nullptr;

    GetExtMotorsInfoFn     GetExtMotorsInfo     = nullptr;
    GetExtMotorsStateFn    GetExtMotorsState    = nullptr;
    GetExtMotorsDataFn     GetExtMotorsData     = nullptr;
    SetExtMotorPosFn       SetExtMotorPos       = nullptr;
    SetExtMotorsDataFn     SetExtMotorsData     = nullptr;

    SetLampParamsFn        SetLampParams        = nullptr;

    GetRegisterFn          GetRegister          = nullptr;
    SetRegisterFn          SetRegister          = nullptr;

    GetIOBoardInfoFn       GetIOBoardInfo       = nullptr;
    GetIOBoardStateFn      GetIOBoardState      = nullptr;
    GetIOBoardVoltageFn    GetIOBoardVoltage    = nullptr;
    SetIOBoardVoltageFn    SetIOBoardVoltage    = nullptr;
    GetIOBoardTestVoltageFn GetIOBoardTestVoltage = nullptr;
    SetIOBoardTestVoltageFn SetIOBoardTestVoltage = nullptr;
    SetIOBoardValveFn      SetIOBoardValve      = nullptr;

    long deviceId = -1;
    long regionToGet = 0;
    uint16_t bitsToGet = 16;

    DllResolve m_loader;
    bool m_opened = false;

    TPSICameraInfoV2* camInfo = nullptr;
    TPSIControllerInfoV2* mcuInfo = nullptr;
    TPSICameraParamsV2* camParam = nullptr;
    TPSICameraStateV2* camState = nullptr;
    TPSICameraScanParamsV2* scanParam = nullptr;
    TPSICCDRegionV2* regList = nullptr;

    long lRegCount = 0;
    double gainV = 0.0;
    double offsetV = 0.0;
    TPSIStepMotor* motorState = nullptr;
    TPSILampParams* lampState = nullptr;
    uint16_t currLampCount = 0;

    void allocateStructs();
    void freeStructs();
    void resetAbi();
};

#endif // CCD_HS101_H
