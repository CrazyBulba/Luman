#ifndef DEVCTRL_H
#define DEVCTRL_H


#pragma once
#include <windows.h>
#include <cstdint>
#include <QString>
#include <QLibrary>

class DevCtrl : public QObject
{
    Q_OBJECT
public:



    ~DevCtrl();

    bool loadDevice (HWND hwnd, uint8_t comPort, const QString& cfgPath, bool showWindow);
    void unload();
    void readCFG();

    // ===== Инициализация =====
    using InitDeviceFn          = bool (__stdcall *)(HWND);
    using InitDeviceExFn        = bool (__stdcall *)(HWND, uint8_t*, const char*);
    using InitDeviceEx2Fn       = bool (__stdcall *)(HWND, uint8_t*, const char*, bool);
    using FreeDeviceFn          = void (__stdcall *)();
    using InitInstrumentFn      = bool (__stdcall *)();

    // ===== Длина волны / дисперсия =====
    using SetWaveLengthFn       = bool (__stdcall *)(long, float, bool);
    using GetWaveLengthFn       = bool (__stdcall *)(long, float*);
    using GetDispersionFn       = bool (__stdcall *)(long, float*);
    using GetMinWLStepFn        = bool (__stdcall *)(long, float*);
    using GetWLInRangeFn        = bool (__stdcall *)(long, float, float*, float*);
    using GetWLInRangeExFn      = bool (__stdcall *)(long, float, float*, float*);

    // ===== Затвор =====
    //PANEL_SHUTTER1...PANEL_SHUTTER4
    using OpenShutterFn         = bool (__stdcall *)(long, bool);
    using CloseShutterFn        = bool (__stdcall *)(long, bool);
    using GetShutterStateFn     = uint8_t (__stdcall *)(long);
    using SetShutterModeFn      = bool (__stdcall *)(long, bool);

    // ===== Состояние / ошибки =====
    using IsOperationFinishedFn = bool (__stdcall *)();
    using GetDeviceErrorFn      = uint8_t (__stdcall *)();
    using CheckConnectionFn     = bool (__stdcall *)();
    using CheckDeviceFn         = bool (__stdcall *)();

    // ===== Устройство =====
    using GetActiveDeviceFn     = int (__stdcall *)();
    using GetDeviceNameFn       = void (__stdcall *)(int, char*);
    using GetSupportedDevicesCountFn = int (__stdcall *)();
    using GetDeviceInfoFn       = bool (__stdcall *)(char*, unsigned long*);
    using GetConfigInfoFn       = bool (__stdcall *)(char*, long*);
    using GetDevicePurposeFn    = int (__stdcall *)();

    // ===== Решётки / турель =====
    using SetTurretFn           = bool (__stdcall *)(long, long);
    using GetTurretPosFn        = bool (__stdcall *)(long, long*);
    using GetTurretPosNameFn    = bool (__stdcall *)(long, long, char*);
    using GetCurGratingParamFn  = bool (__stdcall *)(long, int*, int*);
    using GetCurGratingParamExFn= bool (__stdcall *)(int, int*, int*);
    using GetGratingsCountFn    = int (__stdcall *)(long);
    using GetGratingInformationFn = bool (__stdcall *)(long, int, int*, int*, float*);
    using IsEchelleGratingFn    = bool (__stdcall *)(long);
    using SetResetGratingFn     = bool (__stdcall *)(long);

    // ===== Фильтры =====
    using SetFilterFn           = bool (__stdcall *)(long, long);
    using SetFilterNumFn        = bool (__stdcall *)(long, long);
    using GetFilterFn           = bool (__stdcall *)(long, long*);
    using GetFilterNumFn        = bool (__stdcall *)(long, long*);
    using GetFilterCaptionFn    = bool (__stdcall *)(long, long, char*);
    using GetFilterControlStateFn = uint8_t (__stdcall *)(long);
    using SetFilterControlFn    = void (__stdcall *)(long, uint8_t);

    // ===== Зеркала / щели =====
    using SetMirrorFn           = bool (__stdcall *)(long, long);
    using GetMirrorPosFn        = bool (__stdcall *)(long, long*);
    using GetMirrorPosNameFn    = bool (__stdcall *)(long, long, char*);
    using SetSlitWidthFn        = bool (__stdcall *)(long, float);
    using GetSlitWidthFn        = bool (__stdcall *)(long, float*);
    using SetTurnSlitFn         = bool (__stdcall *)(long, float);
    using GetTurnSlitFn         = bool (__stdcall *)(long, float*);
    using SetTurnSlitControlModeFn = bool (__stdcall *)(long, bool);
    using GetTurnSlitControlModeFn = bool (__stdcall *)(long, bool*);

    // ===== DigitPos / MultiPos =====
    using SetDigitPosValueFn    = bool (__stdcall *)(int64_t, float);
    using GetDigitPosValueFn    = bool (__stdcall *)(int64_t, float*);
    using SetDigitPosExValueFn  = bool (__stdcall *)(int64_t, float);
    using GetDigitPosExValueFn  = bool (__stdcall *)(int64_t, float*);
    using GetDigitPosExCorrectionFn = bool (__stdcall *)(int64_t, float*);
    using SetMultiPosDevFn      = bool (__stdcall *)(long, long);
    using GetMultiPosDevFn      = bool (__stdcall *)(long, long*);

    // ===== Шаги / движение =====
    using MoveByStepsFn         = bool (__stdcall *)(long, long);
    using GetNumStepsFn         = bool (__stdcall *)(long, long*);
    using GetNumStepsExFn       = bool (__stdcall *)(long, long*);
    using StepByStepFn          = bool (__stdcall *)(long, long);
    using SetResetFn            = bool (__stdcall *)(long);
    using SetResetExFn          = bool (__stdcall *)(long);
    using SetPreviousPositionFn = bool (__stdcall *)();

    // ===== Измерения / буфер =====
    using MakeScanFn            = bool (__stdcall *)(long, float, float, float);
    using QueryDataFn           = bool (__stdcall *)(int64_t, int);
    using ReadBufferFn          = bool (__stdcall *)(void*, unsigned long*);
    using GetMeasuredValueFn    = bool (__stdcall *)(long, float*);
    using GetRangeFn            = bool (__stdcall *)(long, float*, float*);

    // ===== Версия / служебные =====
    using GetDevCtrlVersionFn   = int (__stdcall *)();
    using GetFullDevCtrlVersionFn = bool (__stdcall *)(const char*, int*, int*, int*, int*);
    using SetPermissionMessageBoxFn = void (__stdcall *)(bool);
    using WND_MSG_RegisterFn    = void (__stdcall *)(HWND, UINT);
    using ShowDeviceWindowFn    = void (__stdcall *)(long);
    using ShowDeviceWindowExFn  = void (__stdcall *)(int64_t);
    using SetParentControlFn    = void (__stdcall *)(void*);
    using LockPanelsFn          = bool (__stdcall *)(bool);
    using MoveDeviceEnabledFn   = void (__stdcall *)(bool);
    using ShowConfigFn          = bool (__stdcall *)(int);
    using SendByteToCOMFn       = bool (__stdcall *)(uint8_t);
    using GetSubDevicesCountFn  = int (__stdcall *)(int);
    using GetGratingMechanismCountFn = int (__stdcall *)();
    using GetGratingMechanismNameFn = const char* (__stdcall *)(int);
    using GetLampStateFn        = int (__stdcall *)();
    using SetStateFn            = bool (__stdcall *)(int64_t, int);
    using SetInfoTypeFn         = bool (__stdcall *)(int);

    // Указатели
    InitDeviceFn InitDevice = nullptr;
    InitDeviceExFn InitDeviceEx = nullptr;
    InitDeviceEx2Fn InitDeviceEx2 = nullptr; //port number - order number port in os device list!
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

    struct MS7504_CFG
    {
        // 1.
        float currWL = 500.0; //SetWaveLength
        int filtrSel = 1; //Выбор фильтра 1...10 //
        uint8_t filtrAuto = 0; //SetFilterControl

        // 7. Shutter
        bool shtr1 = 0; //0 - close; 1 - open // PANEL_SHUTTER1
        bool shtr2 = 0; //0 - close; 1 - open // PANEL_SHUTTER2

        // 2. Slit
        float slit1Width = 0; // width at um
        //NullPosition=140
        float slit2Width = 0; // width at um
        //NullPosition=340

        // 8. Mirror
        // in MS7504 only 1 mirror to slit1/slit2 - PANEL_MIRROR1
        long  mirror1Pos = 1; // def 1: 1 - slit1, 2 - slit2 ???
        //MirrorPosition1=24575  Exit 1 Slit S2
        //MirrorPosition2=1019 = Exit 2 CCD


        // 5. Grating
        // in MS7504: 4 Gr, by Turret pos:
        // TurretPosition1=15122
        // TurretPosition2=40741
        // TurretPosition3=66355
        // TurretPosition4=91965
        // CurStepPosition=66355
        //


        /*
        1. Текущая длина волны: два виджета один неизменяемы текущий один для редактирования
        2. Заслонка S1 откр/закр
            SetSlitWidth/GetSlitWidth
        3. Синхронизация открытия заслонки: внутр/внеш
        4. Дифракицонная решетка
        5. Фильтр. Подустройство фильтр имеет несколько панелей, у каждой панели есть положения.
            setFilter/GetFilter
        6. Авто/ручн фильтр
        2. Размер щели 1
           Размер щели 2
            [Slit2]
                Visible=0
                IsAutoControl=1
                AutoControl=1
                NumTurret=1
                NumGrating=0
                TwinSlit=0
                DeviceID=58
                CurStepPosition=0
                NullPosition=340
                StepTimeOut=6
                StepSize=5E-0007
                InitWidth=0
                LastWidth=0
                MaxMayStepCount=6200
                RollToBack=100
                GroupIndex=4
                Dimension=dmUM

        8. Зеркало: ccd/щель 2
            function:
                SetMirror
                GetMirrorPos
            cfg:
                DeviceID=54
                CaptionWork=Exit mirror
                CaptionTest=Exit mirror
                Visible=0
                VisibleInWork=1
                VisibleInTest=1
                CurPosition=2
                CurStepPosition=1019
                PositionCount=2
                MaxMayStepCount=26000
                StepTimeOut=2
                ResetTimeOut=1000
                NumMirror=0
                NumShutter=0
                PosCaption1=Exit 1 Slit S2
                PosCaption2=Exit 2 CCD
                MirrorPosition1=24575
                MirrorPosition2=1019
                GroupIndex=3
                VisibleInMenu=1
                EnableInMenu=1
                IsControl=0
        9.
        10. Заслонка S2 откр/закр
*/
        /*
         * Для проведения и установки всех подустройств в приборе использовать  IsOperationFinished и GetDeviceError для получения подробности об ошибке
         */

    };

signals:
    void logStr(const QString &str);

private:
    QLibrary m_lib;

    bool loadDll(const QString& dllPath);
};

#endif // DEVCTRL_H
