#ifndef CCD_HS101_H
#define CCD_HS101_H

#pragma once
#include <QLibrary>
#include <QString>
#include <windows.h>

// Упрощённые структуры (полные — по PDF, здесь только нужное для старта)
struct TPSIControllerInfoV2 {
    long lOSMemory;
    unsigned long dwOSMajorVer, dwOSMinorVer, dwOSPlatform;
    unsigned short wSoftMajorVer, wSoftMinorVer, wFPGAMajorVer, wFPGAMinorVer;
    char szDeviceName[32];
    char szSerial[32];
};

struct TPSICameraInfoV2 {
    unsigned short wWidth, wHeight;
    long wReadoutSpeedCount;
    unsigned short wCoolingType;
    long lTempMin, lTempMax;
    int ReadoutSpeeds[16];
    double dPxlWidth, dPxlHeight;
    // ... остальные поля по необходимости
};

class CCD_HS101
{
public:
    CCD_HS101() = default;
    ~CCD_HS101();

    bool loadDll();
    bool loadCamera();
    void unload();

    // Основные функции
    using InitFn = bool (__cdecl *)(const char*);
    using GetDevCountFn     = long (__stdcall *)(long* devCount);
    using OpenDeviceFn      = long (__stdcall *)(long devNum, TPSIControllerInfoV2* ctrl, TPSICameraInfoV2* cam);
    using CloseDeviceFn     = bool (__stdcall *)(long id);
    using GetLastErrorFn    = const char* (__stdcall *)();
    using SetParametersFn   = long (__stdcall *)(long id, void* params); // уточним структуру позже
    using GetParametersFn   = long (__stdcall *)(long id, void* params, void* scanParams);
    using StartWaitMeasureFn= long (__stdcall *)(long id, long* frames, long* frameSize);
    using GetDataFn         = long (__stdcall *)(long id, long frame, long region, unsigned short bits, void** data);
    using AbortScanFn       = long (__stdcall *)(long id);
    using SetCoolingOnFn    = long (__stdcall *)(long id, long temp);
    using SetCoolingOffFn   = long (__stdcall *)(long id);

    InitFn            Init            = nullptr;
    GetDevCountFn     GetDevCount     = nullptr;
    OpenDeviceFn      OpenDevice      = nullptr;
    CloseDeviceFn     CloseDevice     = nullptr;
    GetLastErrorFn    GetLastError    = nullptr;
    SetParametersFn   SetParameters   = nullptr;
    GetParametersFn   GetParameters   = nullptr;
    StartWaitMeasureFn StartWaitMeasure = nullptr;
    GetDataFn         GetData         = nullptr;
    AbortScanFn       AbortScan       = nullptr;
    SetCoolingOnFn    SetCoolingOn    = nullptr;
    SetCoolingOffFn   SetCoolingOff   = nullptr;

    long deviceId = -1;

private:
    QLibrary m_lib;
    bool m_opened = false;
    TPSICameraInfoV2 camInfo;
    TPSIControllerInfoV2 mcuInfo;

};

#endif // CCD_HS101_H
