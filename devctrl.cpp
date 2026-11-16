#include "devctrl.h"

#include <QDebug>

DevCtrl::~DevCtrl()
{
    FreeDevice();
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

bool DevCtrl::loadDevice(HWND hwnd, int comPort, const QString& cfgPath, bool showWindow)
{
    loadDll("Devctrl.dll");

    uint8_t port = static_cast<uint8_t>(comPort);
        const char* path = nullptr;

        QByteArray cfgUtf8;
        if (!cfgPath.isEmpty()) {
            cfgUtf8 = cfgPath.toUtf8();
            path = cfgUtf8.constData();
        }

        return InitDeviceEx2(hwnd, &port, path, showWindow);

}

void DevCtrl::unload()
{
    if (m_lib.isLoaded())
        m_lib.unload();
}
