#ifndef DEVCTRL_H
#define DEVCTRL_H

#pragma once
#include <windows.h>
#include <cstdint>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include "dllresolve.h"
#include "devctrl_constants.h"

class DevCtrl : public QObject
{
    Q_OBJECT
public:
    ~DevCtrl();

    bool loadDevice(HWND hwnd, uint8_t comPort, const QString& deviceName, bool showWindow);
    void unload();
    bool isLoaded() const { return m_loader.isLoaded(); }

    QVariantMap getSpectrDeviceCfg();

    // High-level device operations
    // grat / pos arguments are 0-based (match combobox currentIndex / DeviceState)
    bool setWL(float wl, int grat, bool resgo);
    bool setTurret(int gratIdx);                 // 0-based grating index
    bool setFilter(int filterIdx, int pos);      // pos is 0-based
    bool setFilterAuto(int filterIdx, bool autoMode);
    bool setShutter(int shutterIdx, bool open);
    bool setSlitWidth(int slitIdx, float width);
    bool setMirror(int mirrorIdx, int pos);      // pos is 0-based
    bool waitForDevice(int timeoutMs);
    // Dispersion of the given grating in nm per pixel; grat is 0-based.
    bool getDispersion(int grat, float* nmPerPixel);
    // Health probe: DLL connection check and current wavelength of the given grating (0-based).
    bool checkConnection();
    bool getWaveLength(int grat, float* wavelength);

    // Device info / diagnostics
    int getActiveDevice();
    bool getDeviceInfo(char* name, unsigned long* id);
    bool getConfigInfo(char* name, long* sn);
    uint8_t getDeviceError();
    void showDeviceWindowEx(int64_t panel);

signals:
    void logStr(const QString &str);

private:
    // Convert device 1-based position to 0-based index for GUI / DeviceState.
    static int toZeroBased(long devicePos) {
        return (devicePos >= 1) ? static_cast<int>(devicePos - 1) : 0;
    }
    // Convert 0-based GUI index to 1-based device position.
    static long toOneBased(int guiIndex) {
        return static_cast<long>(guiIndex >= 0 ? guiIndex + 1 : 1);
    }

    // Map turret position to the panel mask expected by Get/SetWaveLength.
    // Accepts both 0-based (0..3) and 1-based (1..4).
    static long gratingPanelFromTurretPos(long turretPos) {
        switch (turretPos) {
        case 0: return PANEL_GRATING1;   // 0-based first
        case 1: return PANEL_GRATING1;   // 1-based first  (or 0-based second — resolved by caller)
        case 2: return PANEL_GRATING2;
        case 3: return PANEL_GRATING3;
        case 4: return PANEL_GRATING4;
        default: return PANEL_GRATING1;
        }
    }

    static QString errorText(uint8_t code) {
        switch (code) {
        case ALL_OK:               return "OK";
        case RECEIVING_DATA:       return "Receiving data";
        case PREVIOUSPOS_NEED:     return "Previous position needed";
        case DEVICE_NOTFOUND:      return "Device not found";
        case ERROR_OVERFULL:       return "Buffer overfull";
        case ERROR_SYMBOLFAULT:    return "Symbol fault";
        case ERROR_OVERTIME:       return "Operation overtime";
        case ERROR_INTERFACE:      return "Interface error";
        case ERROR_HARDWARE:       return "Hardware error";
        case ERROR_STEPMOTOR:      return "Step motor error";
        case ERROR_UNKNOWNSYMBOL:  return "Unknown symbol";
        case ERROR_UNKNOWNERROR:   return "Unknown error";
        case ERROR_READTIMEOUT:    return "Read timeout";
        case ERROR_WRITETIMEOUT:   return "Write timeout";
        case ERROR_RECEIVEDCODE:   return "Received error code";
        case ERROR_DEVICENOTREADY: return "Device not ready";
        case ERROR_NOTCONNECT:     return "Not connected";
        case ERROR_INIZIALIZE:     return "Initialization error";
        case ERROR_UNKNOWNPORT:    return "Unknown port";
        case ERROR_CONVERTATION:   return "Conversion error";
        case ERROR_INCORRECTPARAM: return "Incorrect parameter";
        case ERROR_UNKNOWNDEVICE:  return "Unknown device";
        case ERROR_RANGE:          return "Out of range";
        case ERROR_RESET:          return "Reset error";
        case ERROR_MEMORY:         return "Memory error";
        default:                   return QString("Unknown (%1)").arg(code);
        }
    }

    void log(const QString& msg) { emit logStr(msg); }
    void logCmd(const QString& cmd, const QString& details = {}) {
        log(details.isEmpty() ? QString("CMD %1").arg(cmd)
                              : QString("CMD %1 | %2").arg(cmd, details));
    }
    void logResult(const QString& cmd, bool ok) {
        if (ok)
            log(QString("%1 → OK").arg(cmd));
        else {
            const uint8_t err = getDeviceError();
            log(QString("%1 → FAIL (err=%2: %3)").arg(cmd).arg(err).arg(errorText(err)));
        }
    }

    // ===== ABI function types =====
    using InitDeviceFn              = bool (__stdcall *)(HWND);
    using InitDeviceExFn            = bool (__stdcall *)(HWND, uint8_t*, const char*);
    using InitDeviceEx2Fn           = bool (__stdcall *)(HWND, uint8_t*, const char*, bool);
    using FreeDeviceFn              = void (__stdcall *)();
    using InitInstrumentFn          = bool (__stdcall *)();

    using SetWaveLengthFn           = bool (__stdcall *)(long, float, bool);
    using GetWaveLengthFn           = bool (__stdcall *)(long, float*);
    using GetDispersionFn           = bool (__stdcall *)(long, float*);
    using GetMinWLStepFn            = bool (__stdcall *)(long, float*);
    using GetWLInRangeFn            = bool (__stdcall *)(long, float, float*, float*);
    using GetWLInRangeExFn          = bool (__stdcall *)(long, float, float*, float*);

    using OpenShutterFn             = bool (__stdcall *)(long, bool);
    using CloseShutterFn            = bool (__stdcall *)(long, bool);
    using GetShutterStateFn         = uint8_t (__stdcall *)(long);
    using SetShutterModeFn          = bool (__stdcall *)(long, bool);

    using IsOperationFinishedFn     = bool (__stdcall *)();
    using GetDeviceErrorFn          = uint8_t (__stdcall *)();
    using CheckConnectionFn         = bool (__stdcall *)();
    using CheckDeviceFn             = bool (__stdcall *)();

    using GetActiveDeviceFn         = int (__stdcall *)();
    using GetDeviceNameFn           = void (__stdcall *)(int, char*);
    using GetSupportedDevicesCountFn= int (__stdcall *)();
    using GetDeviceInfoFn           = bool (__stdcall *)(char*, unsigned long*);
    using GetConfigInfoFn           = bool (__stdcall *)(char*, long*);
    using GetDevicePurposeFn        = int (__stdcall *)();

    using SetTurretFn               = bool (__stdcall *)(long, long);
    using GetTurretPosFn            = bool (__stdcall *)(long, long*);
    using GetTurretPosNameFn        = bool (__stdcall *)(long, long, char*);
    using GetCurGratingParamFn      = bool (__stdcall *)(long, int*, int*);
    using GetCurGratingParamExFn    = bool (__stdcall *)(int, int*, int*);
    using GetGratingsCountFn        = int (__stdcall *)(long);
    using GetGratingInformationFn   = bool (__stdcall *)(long, int, int*, int*, float*);
    using IsEchelleGratingFn        = bool (__stdcall *)(long);
    using SetResetGratingFn         = bool (__stdcall *)(long);

    using SetFilterFn               = bool (__stdcall *)(long, long);
    using SetFilterNumFn            = bool (__stdcall *)(long, long);
    using GetFilterFn               = bool (__stdcall *)(long, long*);
    using GetFilterNumFn            = bool (__stdcall *)(long, long*);
    using GetFilterCaptionFn        = bool (__stdcall *)(long, long, char*);
    using GetFilterControlStateFn   = uint8_t (__stdcall *)(long);
    using SetFilterControlFn        = void (__stdcall *)(long, uint8_t);

    using SetMirrorFn               = bool (__stdcall *)(long, long);
    using GetMirrorPosFn            = bool (__stdcall *)(long, long*);
    using GetMirrorPosNameFn        = bool (__stdcall *)(long, long, char*);
    using SetSlitWidthFn            = bool (__stdcall *)(long, float, bool);  // panel, width, IsSpectralWidth
    using GetSlitWidthFn            = bool (__stdcall *)(long, float*);
    using SetTurnSlitFn             = bool (__stdcall *)(long, float);
    using GetTurnSlitFn             = bool (__stdcall *)(long, float*);
    using SetTurnSlitControlModeFn  = bool (__stdcall *)(long, bool);
    using GetTurnSlitControlModeFn  = bool (__stdcall *)(long, bool*);

    using SetDigitPosValueFn        = bool (__stdcall *)(int64_t, float);
    using GetDigitPosValueFn        = bool (__stdcall *)(int64_t, float*);
    using SetDigitPosExValueFn      = bool (__stdcall *)(int64_t, float);
    using GetDigitPosExValueFn      = bool (__stdcall *)(int64_t, float*);
    using GetDigitPosExCorrectionFn = bool (__stdcall *)(int64_t, float*);
    using SetMultiPosDevFn          = bool (__stdcall *)(long, long);
    using GetMultiPosDevFn          = bool (__stdcall *)(long, long*);

    using MoveByStepsFn             = bool (__stdcall *)(long, long);
    using GetNumStepsFn             = bool (__stdcall *)(long, long*);
    using GetNumStepsExFn           = bool (__stdcall *)(long, long*);
    using StepByStepFn              = bool (__stdcall *)(long, long);
    using SetResetFn                = bool (__stdcall *)(long);
    using SetResetExFn              = bool (__stdcall *)(long);
    using SetPreviousPositionFn     = bool (__stdcall *)();

    using MakeScanFn                = bool (__stdcall *)(long, float, float, float);
    using QueryDataFn               = bool (__stdcall *)(int64_t, int);
    using ReadBufferFn              = bool (__stdcall *)(void*, unsigned long*);
    using GetMeasuredValueFn        = bool (__stdcall *)(long, float*);
    using GetRangeFn                = bool (__stdcall *)(long, float*, float*);

    using GetDevCtrlVersionFn       = int (__stdcall *)();
    using GetFullDevCtrlVersionFn   = bool (__stdcall *)(const char*, int*, int*, int*, int*);
    using SetPermissionMessageBoxFn = void (__stdcall *)(bool);
    using WND_MSG_RegisterFn        = void (__stdcall *)(HWND, UINT);
    using ShowDeviceWindowFn        = void (__stdcall *)(long);
    using ShowDeviceWindowExFn      = void (__stdcall *)(int64_t);
    using SetParentControlFn        = void (__stdcall *)(void*);
    using LockPanelsFn              = bool (__stdcall *)(bool);
    using MoveDeviceEnabledFn       = void (__stdcall *)(bool);
    using ShowConfigFn              = bool (__stdcall *)(int);
    using SendByteToCOMFn           = bool (__stdcall *)(uint8_t);
    using GetSubDevicesCountFn      = int (__stdcall *)(int);
    using GetGratingMechanismCountFn= int (__stdcall *)();
    using GetGratingMechanismNameFn = const char* (__stdcall *)(int);
    using GetLampStateFn            = int (__stdcall *)();
    using SetStateFn                = bool (__stdcall *)(int64_t, int);
    using SetInfoTypeFn             = bool (__stdcall *)(int);

    // ===== Resolved function pointers (private ABI) =====
    InitDeviceFn InitDevice = nullptr;
    InitDeviceExFn InitDeviceEx = nullptr;
    InitDeviceEx2Fn InitDeviceEx2 = nullptr;
    FreeDeviceFn FreeDevice = nullptr;
    InitInstrumentFn InitInstrument = nullptr;

    SetWaveLengthFn SetWaveLength = nullptr;
    GetWaveLengthFn GetWaveLength = nullptr;
    GetDispersionFn GetDispersion = nullptr;
    GetMinWLStepFn GetMinWLStep = nullptr;
    GetWLInRangeFn GetWLInRange = nullptr;
    GetWLInRangeExFn GetWLInRangeEx = nullptr;

    OpenShutterFn OpenShutter = nullptr;
    CloseShutterFn CloseShutter = nullptr;
    GetShutterStateFn GetShutterState = nullptr;
    SetShutterModeFn SetShutterMode = nullptr;

    IsOperationFinishedFn IsOperationFinished = nullptr;
    GetDeviceErrorFn GetDeviceError = nullptr;
    CheckConnectionFn CheckConnection = nullptr;
    CheckDeviceFn CheckDevice = nullptr;

    GetActiveDeviceFn GetActiveDevice = nullptr;
    GetDeviceNameFn GetDeviceName = nullptr;
    GetSupportedDevicesCountFn GetSupportedDevicesCount = nullptr;
    GetDeviceInfoFn GetDeviceInfo = nullptr;
    GetConfigInfoFn GetConfigInfo = nullptr;
    GetDevicePurposeFn GetDevicePurpose = nullptr;

    SetTurretFn SetTurret = nullptr;
    GetTurretPosFn GetTurretPos = nullptr;
    GetTurretPosNameFn GetTurretPosName = nullptr;
    GetCurGratingParamFn GetCurGratingParam = nullptr;
    GetCurGratingParamExFn GetCurGratingParamEx = nullptr;
    GetGratingsCountFn GetGratingsCount = nullptr;
    GetGratingInformationFn GetGratingInformation = nullptr;
    IsEchelleGratingFn IsEchelleGrating = nullptr;
    SetResetGratingFn SetResetGrating = nullptr;

    SetFilterFn SetFilter = nullptr;
    SetFilterNumFn SetFilterNum = nullptr;
    GetFilterFn GetFilter = nullptr;
    GetFilterNumFn GetFilterNum = nullptr;
    GetFilterCaptionFn GetFilterCaption = nullptr;
    GetFilterControlStateFn GetFilterControlState = nullptr;
    SetFilterControlFn SetFilterControl = nullptr;

    SetMirrorFn SetMirror = nullptr;
    GetMirrorPosFn GetMirrorPos = nullptr;
    GetMirrorPosNameFn GetMirrorPosName = nullptr;
    SetSlitWidthFn SetSlitWidth = nullptr;
    GetSlitWidthFn GetSlitWidth = nullptr;
    SetTurnSlitFn SetTurnSlit = nullptr;
    GetTurnSlitFn GetTurnSlit = nullptr;
    SetTurnSlitControlModeFn SetTurnSlitControlMode = nullptr;
    GetTurnSlitControlModeFn GetTurnSlitControlMode = nullptr;

    SetDigitPosValueFn SetDigitPosValue = nullptr;
    GetDigitPosValueFn GetDigitPosValue = nullptr;
    SetDigitPosExValueFn SetDigitPosExValue = nullptr;
    GetDigitPosExValueFn GetDigitPosExValue = nullptr;
    GetDigitPosExCorrectionFn GetDigitPosExCorrection = nullptr;
    SetMultiPosDevFn SetMultiPosDev = nullptr;
    GetMultiPosDevFn GetMultiPosDev = nullptr;

    MoveByStepsFn MoveBySteps = nullptr;
    GetNumStepsFn GetNumSteps = nullptr;
    GetNumStepsExFn GetNumStepsEx = nullptr;
    StepByStepFn StepByStep = nullptr;
    SetResetFn SetReset = nullptr;
    SetResetExFn SetResetEx = nullptr;
    SetPreviousPositionFn SetPreviousPosition = nullptr;

    MakeScanFn MakeScan = nullptr;
    QueryDataFn QueryData = nullptr;
    ReadBufferFn ReadBuffer = nullptr;
    GetMeasuredValueFn GetMeasuredValue = nullptr;
    GetRangeFn GetRange = nullptr;

    GetDevCtrlVersionFn GetDevCtrlVersion = nullptr;
    GetFullDevCtrlVersionFn GetFullDevCtrlVersion = nullptr;
    SetPermissionMessageBoxFn SetPermissionMessageBox = nullptr;
    WND_MSG_RegisterFn WND_MSG_Register = nullptr;
    ShowDeviceWindowFn ShowDeviceWindow = nullptr;
    ShowDeviceWindowExFn ShowDeviceWindowEx = nullptr;
    SetParentControlFn SetParentControl = nullptr;
    LockPanelsFn LockPanels = nullptr;
    MoveDeviceEnabledFn MoveDeviceEnabled = nullptr;
    ShowConfigFn ShowConfig = nullptr;
    SendByteToCOMFn SendByteToCOM = nullptr;
    GetSubDevicesCountFn GetSubDevicesCount = nullptr;
    GetGratingMechanismCountFn GetGratingMechanismCount = nullptr;
    GetGratingMechanismNameFn GetGratingMechanismName = nullptr;
    GetLampStateFn GetLampState = nullptr;
    SetStateFn SetState = nullptr;
    SetInfoTypeFn SetInfoType = nullptr;

    DllResolve m_loader;
    bool m_deviceInitialized = false;

    bool loadDll(const QString& dllPath);
};

#endif // DEVCTRL_H
