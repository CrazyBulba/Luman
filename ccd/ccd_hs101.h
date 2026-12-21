#ifndef CCD_HS101_H
#define CCD_HS101_H

#pragma once
#include <QLibrary>
#include <QString>
#include <windows.h>
#include "QVector"

#include "ccd_constants.h"
#include "ccd_errors.h"
#include "ccd_structures.h"

class CCD_HS101 : public QObject
{
    Q_OBJECT
public:


    CCD_HS101() = default;
    ~CCD_HS101();

    bool loadDll();
    bool loadCamera();
    void unload();

    bool readFrame(uint16_t *ccdBuffer);

    // ===== Инициализация / устройство =====
    using InitFn                 = bool     (__stdcall *)(const char* ipAddress);
    using GetDevCountFn          = long     (__stdcall *)(long* devCount);
    using OpenDeviceFn           = long     (__stdcall *)(long devNum, TPSIControllerInfoV2* ctrl, TPSICameraInfoV2* cam);
    using CloseDeviceFn          = bool     (__stdcall *)(long id);
    using GetLastErrorFn         = const char* (__stdcall *)();
    using ChangeDeviceIPFn       = long     (__stdcall *)(long id, const char* ip);          // inferred
    using ChangeDeviceSerialFn   = long     (__stdcall *)(long id, const char* serial);      // inferred
    using ShutdownDeviceSoftFn   = long     (__stdcall *)(long id);                          // inferred
    using SetLoggingModeFn       = long     (__stdcall *)(long id, long mode);               // inferred
    using GetDeviceLogFn         = long     (__stdcall *)(long id, char* buffer, long size); // inferred

    // ===== Состояние и параметры камеры =====
    using GetCameraStateFn       = long     (__stdcall *)(long id, TPSICameraStateV2* cameraState,
                                                          TMotorsState* motorsState, uint16_t* currLampCount,
                                                          TPSILampsState* lampsState);
    using SetParametersFn        = long     (__stdcall *)(long id, TPSICameraParamsV2* params);
    using GetParametersFn        = long     (__stdcall *)(long id, TPSICameraParamsV2* camParams,
                                                          TPSICameraScanParamsV2* camScanParams);

    // ===== Gain / Offset / ADC =====
    using SetGainFn              = long     (__stdcall *)(long id, double value);
    using GetGainFn              = long     (__stdcall *)(long id, double* value);
    using SetOffsetFn            = long     (__stdcall *)(long id, double value);
    using GetOffsetFn            = long     (__stdcall *)(long id, double* value);
    using SetADCFn               = long     (__stdcall *)(long id, double gain, double offset); // inferred (или через регистры)
    using GetADCFn               = long     (__stdcall *)(long id, double* gain, double* offset); // inferred

    // ===== Регионы =====
    using GetRegionsFn           = long     (__stdcall *)(long id, long* regCount, TPSICCDRegionsV2* regions);
    using SetRegionsFn           = long     (__stdcall *)(long id, long regCount, TPSICCDRegionsV2* regions);

    // ===== Охлаждение / вентиляторы =====
    using SetCoolingOnFn         = long     (__stdcall *)(long id, long temp);
    using SetCoolingOffFn        = long     (__stdcall *)(long id);
    using SetFanStateFn          = long     (__stdcall *)(long id, long fanNum, long state);

    // ===== Сканирование / данные =====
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
    using ReadPictureFn          = long     (__stdcall *)(long id, void* buffer, long size);  // inferred
    using WritePictureFn         = long     (__stdcall *)(long id, void* buffer, long size);  // inferred

    // ===== Шаговые двигатели (внутренние) =====
    using CalibrateMotorsFn      = long     (__stdcall *)(long id);                           // inferred
    using MoveStepMotorFn        = long     (__stdcall *)(long id, long motorNum, long direction, long steps); // inferred
    using SetStepMotorParamsFn   = long     (__stdcall *)(long id, long motorNum, TPSIStepMotor* params);      // inferred

    // ===== Внешние двигатели =====
    using GetExtMotorsInfoFn     = long     (__stdcall *)(long id, TExtMotorsInfo* info);     // inferred
    using GetExtMotorsStateFn    = long     (__stdcall *)(long id, TExtMotorsState* state);   // inferred
    using GetExtMotorsDataFn     = long     (__stdcall *)(long id, void* data, long size);    // inferred
    using SetExtMotorPosFn       = long     (__stdcall *)(long id, long motorNum, long position); // inferred
    using SetExtMotorsDataFn     = long     (__stdcall *)(long id, void* data, long size);    // inferred

    // ===== Лампы =====
    using SetLampParamsFn        = long     (__stdcall *)(long id, long lampNum, TPSILampParams* params); // inferred

    // ===== Регистры =====
    using GetRegisterFn          = long     (__stdcall *)(long id, TPSIRegisterParams* reg);  // inferred
    using SetRegisterFn          = long     (__stdcall *)(long id, TPSIRegisterParams* reg);  // inferred

    // ===== IO Board / MFC =====
    using GetIOBoardInfoFn       = long     (__stdcall *)(long id, TPSI_MFC_Info* info);      // inferred
    using GetIOBoardStateFn      = long     (__stdcall *)(long id, TPSI_MFC_State* state);    // inferred
    using GetIOBoardVoltageFn    = long     (__stdcall *)(long id, long channel, int32_t* voltage); // inferred
    using SetIOBoardVoltageFn    = long     (__stdcall *)(long id, long channel, int32_t voltage);  // inferred
    using GetIOBoardTestVoltageFn= long     (__stdcall *)(long id, long channel, int32_t* voltage); // inferred
    using SetIOBoardTestVoltageFn= long     (__stdcall *)(long id, long channel, int32_t voltage);  // inferred
    using SetIOBoardValveFn      = long     (__stdcall *)(long id, long valve, long state);   // inferred (PSI_BOARD_MFC_VALVE_*)


    // ===== Указатели =====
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



signals:
    void logStr(const QString &str);


private:

    long deviceId = -1;
    long regionToGet = 0;
    uint16_t bitsToGet = 16;

    QLibrary m_lib;
    bool m_opened = false;

    //structures
    TPSICameraInfoV2* camInfo = nullptr;
    TPSIControllerInfoV2* mcuInfo = nullptr;

    TPSICameraParamsV2* camParam = nullptr;
    TPSICameraStateV2* camState = nullptr;

    TPSICameraScanParamsV2* scanParam = nullptr;

    TPSICCDRegionV2* regList = nullptr;

    long lRegCount = 0;
    double gainV = 0.0;
    double offsetV = 0.0;
    //RFU
    TPSIStepMotor* motorState = nullptr;
    TPSILampParams* lampState = nullptr;
    uint16_t currLampCount = 0;

    void allocateStructs();
    void freeStructs();



public:

    QVariantMap readCCDParam();

};

#endif // CCD_HS101_H
