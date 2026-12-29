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
    // Health probe (ping + GetCameraState). Fills telemetry only; does not touch settings.
    bool readCameraState(QVariantMap& telemetry);

    // High-level setters (log + error handling)
    bool setGain(double value);
    bool setOffset(double value);
    bool setCooling(bool on, int temperatureC = 0);
    bool setParameters(const TPSICameraParamsV2& params);
    // Applies DeviceState keys of the camera (currently Exposure + ExpUnit) on top of the current parameters.
    bool applySettings(const QVariantMap& settings);

signals:
    void logStr(const QString &str);

private:
    static QString errorText(long code) {
        switch (code) {
        case PSI_ACK_NO_ERROR:                          return "OK";
        case PSI_ACK_ERROR:                             return "Generic error";
        case PSI_ACK_ERROR_FATAL:                       return "Fatal error";
        case PSI_ERROR_INVALID_INDEX:                   return "Invalid index";
        case PSI_ERROR_INVALID_POINTER:                 return "Invalid pointer";
        case PSI_ERROR_NO_MEMORY:                       return "No memory";
        case PSI_ERROR_INVALID_VALUE:                   return "Invalid value";
        case PSI_ERROR_OPERATION_NOT_SUPPORTED:         return "Operation not supported";
        case PSI_ERROR_NET_CONNECTION_FAILED:           return "Network connection failed";
        case PSI_ERROR_NET_READ_TIMEOUT:                return "Network read timeout";
        case PSI_ERROR_NET_WRITE_TIMEOUT:               return "Network write timeout";
        case PSI_ERROR_CCD_NO_CONNECTION:               return "No connection to CCD";
        case PSI_ERROR_CCD_INVALID_REGION:              return "Invalid region";
        case PSI_ERROR_CCD_UNKNOWN_COMMAND:             return "Unknown command";
        case PSI_ERROR_CCD_INVALID_PACKET:              return "Invalid packet";
        case PSI_ERROR_CCD_RUN_PROGRAM_ERROR:           return "Run program error";
        case PSI_ERROR_CCD_GENERATOR_ERROR:             return "Generator error";
        case PSI_ERROR_CCD_INVALID_DELAYS:              return "Invalid delays";
        case PSI_ERROR_CCD_TEST_MEMORY:                 return "Memory test failed";
        case PSI_ERROR_CCD_RAM_NOT_EXISTS:              return "RAM not exists";
        case PSI_ERROR_THERM_CAMERA_OVERHEATING:        return "Camera overheating";
        case PSI_ERROR_THERM_RADIATOR_OVERHEATING:      return "Radiator overheating";
        case PSI_ERROR_THERM_CANNOT_SET_TEMP:           return "Cannot set temperature";
        case PSI_ERROR_STEPMOTOR_INVALID_STEP_POS:      return "Invalid step position";
        case PSI_ERROR_STEPMOTOR_MOVE_BEHIND_LEFT_LIMIT: return "Move behind left limit";
        case PSI_ERROR_STEPMOTOR_MOVE_BEHIND_RIGHT_LIMIT: return "Move behind right limit";
        case PSI_ERROR_PRM_BAD_FRAME_SIZE:              return "Bad frame size";
        case PSI_ERROR_PRM_BAD_NUM_REGIONS:             return "Bad number of regions";
        case PSI_ERROR_PRM_OVERLAP_REGIONS:             return "Overlapping regions";
        case PSI_ERROR_PRM_BAD_SPEED_CCD:               return "Bad readout speed";
        case PSI_ERROR_SYSTEM_FUNCTION_BUSY:            return "Function busy";
        case PSI_ERROR_NO_TERMOSENSOR:                  return "No thermo sensor";
        default:                                        return QString("Unknown (%1)").arg(code);
        }
    }

    void log(const QString& msg) { emit logStr(msg); }
    void logError(const QString& context, long code = 0) {
        QString dllStr;
        if (GetLastError)
            dllStr = QString::fromLocal8Bit(GetLastError()).trimmed();

        QString mapped = errorText(code);
        QString details;
        if (code != 0)
            details = QString("err=%1: %2").arg(code).arg(mapped);
        if (!dllStr.isEmpty() && dllStr != mapped)
            details = details.isEmpty() ? dllStr : details + " / " + dllStr;

        if (details.isEmpty())
            details = "unknown error";

        log(QString("%1 → FAIL (%2)").arg(context, details));
    }

    // Low-level connection guard (ICMP, short timeout). Call before any network ABI function.
    bool ensureConnected(const char* op = nullptr);

    static bool isHostReachable(const QString& ip, int timeoutMs = 800);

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
    using SetParametersFn        = long     (__stdcall *)(long id, TPSICameraParamsV2 params);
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
    uint16_t bitsToGet = PSI_CCD_DATA_16BIT;

    DllResolve m_loader;
    bool m_opened = false;
    QString m_ipAddress;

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
