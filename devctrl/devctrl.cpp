#include "devctrl.h"

#include <QDebug>
#include "QDir"
#include "QCoreApplication"
#include "devctrl/devctrl_constants.h"
#include <QElapsedTimer>
#include <QThread>
#include "devctrl_GetIndex.h"

DevCtrl::~DevCtrl()
{
    if (m_deviceInitialized && FreeDevice)
        FreeDevice();
    m_deviceInitialized = false;
    unload();
}

bool DevCtrl::loadDll(const QString& dllPath)
{
    m_lib.setFileName(dllPath);
    if (!m_lib.load()) {
        qWarning() << "Failed to load Devctrl:" << m_lib.errorString();
        return false;
    }

#define RESOLVE(name) name = (name##Fn)m_lib.resolve(#name)

    RESOLVE(InitDevice);
    RESOLVE(InitDeviceEx);
    RESOLVE(InitDeviceEx2);
    RESOLVE(FreeDevice);
    RESOLVE(InitInstrument);
    RESOLVE(SetWaveLength);
    RESOLVE(GetWaveLength);
    RESOLVE(GetDispersion);
    RESOLVE(GetMinWLStep);
    RESOLVE(GetWLInRange);
    RESOLVE(GetWLInRangeEx);
    RESOLVE(OpenShutter);
    RESOLVE(CloseShutter);
    RESOLVE(GetShutterState);
    RESOLVE(SetShutterMode);
    RESOLVE(IsOperationFinished);
    RESOLVE(GetDeviceError);
    RESOLVE(CheckConnection);
    RESOLVE(CheckDevice);
    RESOLVE(GetActiveDevice);
    RESOLVE(GetDeviceName);
    RESOLVE(GetSupportedDevicesCount);
    RESOLVE(GetDeviceInfo);
    RESOLVE(GetConfigInfo);
    RESOLVE(GetDevicePurpose);
    RESOLVE(SetTurret);
    RESOLVE(GetTurretPos);
    RESOLVE(GetTurretPosName);
    RESOLVE(GetCurGratingParam);
    RESOLVE(GetCurGratingParamEx);
    RESOLVE(GetGratingsCount);
    RESOLVE(GetGratingInformation);
    RESOLVE(IsEchelleGrating);
    RESOLVE(SetResetGrating);
    RESOLVE(SetFilter);
    RESOLVE(SetFilterNum);
    RESOLVE(GetFilter);
    RESOLVE(GetFilterNum);
    RESOLVE(GetFilterCaption);
    RESOLVE(GetFilterControlState);
    RESOLVE(SetFilterControl);
    RESOLVE(SetMirror);
    RESOLVE(GetMirrorPos);
    RESOLVE(GetMirrorPosName);
    RESOLVE(SetSlitWidth);
    RESOLVE(GetSlitWidth);
    RESOLVE(SetTurnSlit);
    RESOLVE(GetTurnSlit);
    RESOLVE(SetTurnSlitControlMode);
    RESOLVE(GetTurnSlitControlMode);
    RESOLVE(SetDigitPosValue);
    RESOLVE(GetDigitPosValue);
    RESOLVE(SetDigitPosExValue);
    RESOLVE(GetDigitPosExValue);
    RESOLVE(GetDigitPosExCorrection);
    RESOLVE(SetMultiPosDev);
    RESOLVE(GetMultiPosDev);
    RESOLVE(MoveBySteps);
    RESOLVE(GetNumSteps);
    RESOLVE(GetNumStepsEx);
    RESOLVE(StepByStep);
    RESOLVE(SetReset);
    RESOLVE(SetResetEx);
    RESOLVE(SetPreviousPosition);
    RESOLVE(MakeScan);
    RESOLVE(QueryData);
    RESOLVE(ReadBuffer);
    RESOLVE(GetMeasuredValue);
    RESOLVE(GetRange);
    RESOLVE(GetDevCtrlVersion);
    RESOLVE(GetFullDevCtrlVersion);
    RESOLVE(SetPermissionMessageBox);
    RESOLVE(WND_MSG_Register);
    RESOLVE(ShowDeviceWindow);
    RESOLVE(ShowDeviceWindowEx);
    RESOLVE(SetParentControl);
    RESOLVE(LockPanels);
    RESOLVE(MoveDeviceEnabled);
    RESOLVE(ShowConfig);
    RESOLVE(SendByteToCOM);
    RESOLVE(GetSubDevicesCount);
    RESOLVE(GetGratingMechanismCount);
    RESOLVE(GetGratingMechanismName);
    RESOLVE(GetLampState);
    RESOLVE(SetState);
    RESOLVE(SetInfoType);

#undef RESOLVE

    if (!InitDeviceEx2 || !FreeDevice || !SetWaveLength || !GetWaveLength || !IsOperationFinished) {
        qWarning() << "Critical DevCtrl functions missing";
        unload();
        return false;
    }
    bool status = false;
    int fullDevCtrlVer[4] = {0,0,0,0,};
    status = GetFullDevCtrlVersion(nullptr, &fullDevCtrlVer[0], &fullDevCtrlVer[1], &fullDevCtrlVer[2], &fullDevCtrlVer[3]);
    if (status)
    {
        qDebug() << "Major " << fullDevCtrlVer[0] << " Minor" << fullDevCtrlVer[1] << " Release" << fullDevCtrlVer[2] <<" Build" << fullDevCtrlVer[3];
        qDebug() << "Dll loaded succes";
    }

    return status;
}

bool DevCtrl::loadDevice(HWND hwnd, uint8_t comPort, const QString& deviceName, bool showWindow)
{
    // Повторная загрузка на тот же экземпляр: сначала корректно освобождаем предыдущее устройство
    if (m_deviceInitialized && FreeDevice)
        FreeDevice();
    m_deviceInitialized = false;

    QString fullPath = QDir::toNativeSeparators(
        QCoreApplication::applicationDirPath() + "/Devctrl_" + deviceName + ".dll");

    if (!loadDll(fullPath))
        return false;

    if (!InitDeviceEx2) {
        qWarning() << "InitDeviceEx2 is not available in" << fullPath;
        unload();
        return false;
    }

    m_deviceInitialized = InitDeviceEx2(hwnd, &comPort, nullptr, showWindow);
    return m_deviceInitialized;
}

void DevCtrl::unload()
{
    if (m_lib.isLoaded())
        m_lib.unload();
}

void DevCtrl::readCFG()
{

}

QVariantMap DevCtrl::getSpectrDeviceCfg()
{
    QVariantMap cfg;
    long filtrNum;
    long lNumGrating;
    long mirrorPos;
    float slLengthWave;
    float slWidth1;
    float slWidth2;
    uint8_t filterMode;
    uint8_t shutterState;

    GetTurretPos(PANEL_TURRET1,&lNumGrating);
    GetWaveLength(lNumGrating,&slLengthWave);
    GetFilter(PANEL_FILTER1,&filtrNum);
    filterMode = GetFilterControlState(PANEL_FILTER1);
    shutterState = GetShutterState(PANEL_SHUTTER1);
    GetSlitWidth(PANEL_SLIT1,&slWidth1);
    GetSlitWidth(PANEL_SLIT2,&slWidth2);
    GetMirrorPos(PANEL_MIRROR1,&mirrorPos);


    cfg["WL"]               = slLengthWave;
    cfg["GR"]               = getGrattingIndex(lNumGrating);
    cfg["FLTR"]             = getFiltrIndex(filtrNum);
    cfg["FLTRAUTO"]         = filterMode;
    cfg["SHTR1"]            = shutterState;
    cfg["SLIT1"]            = slWidth1;
    cfg["SLIT2"]            = slWidth2;
    cfg["CURREXIT"]         = getMirrorIndex(mirrorPos);

    return cfg;
}

bool DevCtrl::setWL(float wl, int grat, bool resgo)
{
    float panel = 0;
    switch (grat)
    {
    case 0:
        panel = PANEL_GRATING1;
        break;
    case 1:
        panel = PANEL_GRATING2;
        break;
    case 2:
        panel = PANEL_GRATING3;
        break;
    case 3:
        panel = PANEL_GRATING4;
        break;
    default:
        break;
    }

    if (!SetWaveLength) {
        qWarning() << "SetWaveLength is not available";
        return false;
    }

    SetWaveLength(panel, wl, resgo);
    //TODO: расчитывать примерное время поворота решетки с учетом ее скорости и количеству шагов
    //или GetTurretPos() - но вряд ли будет воркать
    waitForDevice(60000);
    return true;
}

bool DevCtrl::setFilter(int filterIdx, int pos)
{
    int64_t panel = PANEL_FILTER1;
    switch (filterIdx)
    {
    case 0: panel = PANEL_FILTER1; break;
    case 1: panel = PANEL_FILTER2; break;
    case 2: panel = PANEL_FILTER3; break;
    case 3: panel = PANEL_FILTER4; break;
    default: break;
    }
    if (SetFilter)
        return SetFilter(panel, pos);
    return false;
}

bool DevCtrl::setFilterAuto(int filterIdx, bool autoMode)
{
    int64_t panel = PANEL_FILTER1;
    switch (filterIdx)
    {
    case 0: panel = PANEL_FILTER1; break;
    case 1: panel = PANEL_FILTER2; break;
    default: break;
    }
    if (SetFilterControl)
    {
        SetFilterControl(panel, autoMode ? FC_AUTO : FC_MANUAL);
        return true;
    }
    return false;
}

bool DevCtrl::setShutter(int shutterIdx, bool open)
{
    int64_t panel = PANEL_SHUTTER1;
    switch (shutterIdx)
    {
    case 0: panel = PANEL_SHUTTER1; break;
    case 1: panel = PANEL_SHUTTER2; break;
    case 2: panel = PANEL_SHUTTER3; break;
    case 3: panel = PANEL_SHUTTER4; break;
    default: break;
    }
    if (open && OpenShutter)
        return OpenShutter(panel, true);
    else if (!open && CloseShutter)
        return CloseShutter(panel, true);
    return false;
}

bool DevCtrl::setSlitWidth(int slitIdx, float width)
{
    int64_t panel = PANEL_SLIT1;
    switch (slitIdx)
    {
    case 0: panel = PANEL_SLIT1; break;
    case 1: panel = PANEL_SLIT2; break;
    case 2: panel = PANEL_SLIT3; break;
    case 3: panel = PANEL_SLIT4; break;
    default: break;
    }
    if (SetSlitWidth)
        return SetSlitWidth(panel, width);
    return false;
}

bool DevCtrl::setMirror(int mirrorIdx, int pos)
{
    int64_t panel = PANEL_MIRROR1;
    switch (mirrorIdx)
    {
    case 0: panel = PANEL_MIRROR1; break;
    case 1: panel = PANEL_MIRROR2; break;
    case 2: panel = PANEL_MIRROR3; break;
    case 3: panel = PANEL_MIRROR4; break;
    default: break;
    }
    if (SetMirror)
        return SetMirror(panel, pos);
    return false;
}

bool DevCtrl::waitForDevice(int timeoutMs)
{
    if (!IsOperationFinished) {
        qWarning() << "IsOperationFinished is not available";
        return false;
    }

    QElapsedTimer t;
    t.start();
    while (t.elapsed() < timeoutMs)
    {
        if (IsOperationFinished())
            return true;
        QThread::msleep(50);
    }
    qDebug() << "waitForDevice timeout";
    return false;
}

