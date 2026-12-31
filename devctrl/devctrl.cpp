#include "devctrl.h"

#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include "QDir"
#include "QCoreApplication"
#include "devctrl/devctrl_constants.h"
#include <QElapsedTimer>
#include <QThread>

DevCtrl::~DevCtrl()
{
    if (m_deviceInitialized && FreeDevice)
        FreeDevice();
    m_deviceInitialized = false;
    unload();
}

bool DevCtrl::loadDll(const QString& dllPath)
{
    unload();

    if (!m_loader.load(dllPath)) {
        log(QString("Failed to load DevCtrl DLL: %1 (%2)").arg(dllPath, m_loader.errorString()));
        qWarning() << "Failed to load DevCtrl:" << m_loader.errorString();
        return false;
    }

    // Required symbols
    InitDevice        = m_loader.required<InitDeviceFn>("InitDevice");
    InitDeviceEx      = m_loader.required<InitDeviceExFn>("InitDeviceEx");
    InitDeviceEx2     = m_loader.required<InitDeviceEx2Fn>("InitDeviceEx2");
    FreeDevice        = m_loader.required<FreeDeviceFn>("FreeDevice");
    IsOperationFinished = m_loader.required<IsOperationFinishedFn>("IsOperationFinished");
    GetDeviceError    = m_loader.required<GetDeviceErrorFn>("GetDeviceError");
    SetWaveLength     = m_loader.required<SetWaveLengthFn>("SetWaveLength");
    GetWaveLength     = m_loader.required<GetWaveLengthFn>("GetWaveLength");

    // Optional symbols (depend on device/driver version)
    InitInstrument          = m_loader.optional<InitInstrumentFn>("InitInstrument");
    GetDispersion           = m_loader.optional<GetDispersionFn>("GetDispersion");
    GetMinWLStep            = m_loader.optional<GetMinWLStepFn>("GetMinWLStep");
    GetWLInRange            = m_loader.optional<GetWLInRangeFn>("GetWLInRange");
    GetWLInRangeEx          = m_loader.optional<GetWLInRangeExFn>("GetWLInRangeEx");
    OpenShutter             = m_loader.optional<OpenShutterFn>("OpenShutter");
    CloseShutter            = m_loader.optional<CloseShutterFn>("CloseShutter");
    GetShutterState         = m_loader.optional<GetShutterStateFn>("GetShutterState");
    SetShutterMode          = m_loader.optional<SetShutterModeFn>("SetShutterMode");
    CheckConnection         = m_loader.optional<CheckConnectionFn>("CheckConnection");
    CheckDevice             = m_loader.optional<CheckDeviceFn>("CheckDevice");
    GetActiveDevice         = m_loader.optional<GetActiveDeviceFn>("GetActiveDevice");
    GetDeviceName           = m_loader.optional<GetDeviceNameFn>("GetDeviceName");
    GetSupportedDevicesCount= m_loader.optional<GetSupportedDevicesCountFn>("GetSupportedDevicesCount");
    GetDeviceInfo           = m_loader.optional<GetDeviceInfoFn>("GetDeviceInfo");
    GetConfigInfo           = m_loader.optional<GetConfigInfoFn>("GetConfigInfo");
    GetDevicePurpose        = m_loader.optional<GetDevicePurposeFn>("GetDevicePurpose");
    SetTurret               = m_loader.optional<SetTurretFn>("SetTurret");
    GetTurretPos            = m_loader.optional<GetTurretPosFn>("GetTurretPos");
    GetTurretPosName        = m_loader.optional<GetTurretPosNameFn>("GetTurretPosName");
    GetCurGratingParam      = m_loader.optional<GetCurGratingParamFn>("GetCurGratingParam");
    GetCurGratingParamEx    = m_loader.optional<GetCurGratingParamExFn>("GetCurGratingParamEx");
    GetGratingsCount        = m_loader.optional<GetGratingsCountFn>("GetGratingsCount");
    GetGratingInformation   = m_loader.optional<GetGratingInformationFn>("GetGratingInformation");
    IsEchelleGrating        = m_loader.optional<IsEchelleGratingFn>("IsEchelleGrating");
    SetResetGrating         = m_loader.optional<SetResetGratingFn>("SetResetGrating");
    SetFilter               = m_loader.optional<SetFilterFn>("SetFilter");
    SetFilterNum            = m_loader.optional<SetFilterNumFn>("SetFilterNum");
    GetFilter               = m_loader.optional<GetFilterFn>("GetFilter");
    GetFilterNum            = m_loader.optional<GetFilterNumFn>("GetFilterNum");
    GetFilterCaption        = m_loader.optional<GetFilterCaptionFn>("GetFilterCaption");
    GetFilterControlState   = m_loader.optional<GetFilterControlStateFn>("GetFilterControlState");
    SetFilterControl        = m_loader.optional<SetFilterControlFn>("SetFilterControl");
    SetMirror               = m_loader.optional<SetMirrorFn>("SetMirror");
    GetMirrorPos            = m_loader.optional<GetMirrorPosFn>("GetMirrorPos");
    GetMirrorPosName        = m_loader.optional<GetMirrorPosNameFn>("GetMirrorPosName");
    SetSlitWidth            = m_loader.optional<SetSlitWidthFn>("SetSlitWidth");
    GetSlitWidth            = m_loader.optional<GetSlitWidthFn>("GetSlitWidth");
    SetTurnSlit             = m_loader.optional<SetTurnSlitFn>("SetTurnSlit");
    GetTurnSlit             = m_loader.optional<GetTurnSlitFn>("GetTurnSlit");
    SetTurnSlitControlMode  = m_loader.optional<SetTurnSlitControlModeFn>("SetTurnSlitControlMode");
    GetTurnSlitControlMode  = m_loader.optional<GetTurnSlitControlModeFn>("GetTurnSlitControlMode");
    SetDigitPosValue        = m_loader.optional<SetDigitPosValueFn>("SetDigitPosValue");
    GetDigitPosValue        = m_loader.optional<GetDigitPosValueFn>("GetDigitPosValue");
    SetDigitPosExValue      = m_loader.optional<SetDigitPosExValueFn>("SetDigitPosExValue");
    GetDigitPosExValue      = m_loader.optional<GetDigitPosExValueFn>("GetDigitPosExValue");
    GetDigitPosExCorrection = m_loader.optional<GetDigitPosExCorrectionFn>("GetDigitPosExCorrection");
    SetMultiPosDev          = m_loader.optional<SetMultiPosDevFn>("SetMultiPosDev");
    GetMultiPosDev          = m_loader.optional<GetMultiPosDevFn>("GetMultiPosDev");
    MoveBySteps             = m_loader.optional<MoveByStepsFn>("MoveBySteps");
    GetNumSteps             = m_loader.optional<GetNumStepsFn>("GetNumSteps");
    GetNumStepsEx           = m_loader.optional<GetNumStepsExFn>("GetNumStepsEx");
    StepByStep              = m_loader.optional<StepByStepFn>("StepByStep");
    SetReset                = m_loader.optional<SetResetFn>("SetReset");
    SetResetEx              = m_loader.optional<SetResetExFn>("SetResetEx");
    SetPreviousPosition     = m_loader.optional<SetPreviousPositionFn>("SetPreviousPosition");
    MakeScan                = m_loader.optional<MakeScanFn>("MakeScan");
    QueryData               = m_loader.optional<QueryDataFn>("QueryData");
    ReadBuffer              = m_loader.optional<ReadBufferFn>("ReadBuffer");
    GetMeasuredValue        = m_loader.optional<GetMeasuredValueFn>("GetMeasuredValue");
    GetRange                = m_loader.optional<GetRangeFn>("GetRange");
    GetDevCtrlVersion       = m_loader.optional<GetDevCtrlVersionFn>("GetDevCtrlVersion");
    GetFullDevCtrlVersion   = m_loader.optional<GetFullDevCtrlVersionFn>("GetFullDevCtrlVersion");
    SetPermissionMessageBox = m_loader.optional<SetPermissionMessageBoxFn>("SetPermissionMessageBox");
    WND_MSG_Register        = m_loader.optional<WND_MSG_RegisterFn>("WND_MSG_Register");
    ShowDeviceWindow        = m_loader.optional<ShowDeviceWindowFn>("ShowDeviceWindow");
    ShowDeviceWindowEx      = m_loader.optional<ShowDeviceWindowExFn>("ShowDeviceWindowEx");
    SetParentControl        = m_loader.optional<SetParentControlFn>("SetParentControl");
    LockPanels              = m_loader.optional<LockPanelsFn>("LockPanels");
    MoveDeviceEnabled       = m_loader.optional<MoveDeviceEnabledFn>("MoveDeviceEnabled");
    ShowConfig              = m_loader.optional<ShowConfigFn>("ShowConfig");
    SendByteToCOM           = m_loader.optional<SendByteToCOMFn>("SendByteToCOM");
    GetSubDevicesCount      = m_loader.optional<GetSubDevicesCountFn>("GetSubDevicesCount");
    GetGratingMechanismCount= m_loader.optional<GetGratingMechanismCountFn>("GetGratingMechanismCount");
    GetGratingMechanismName = m_loader.optional<GetGratingMechanismNameFn>("GetGratingMechanismName");
    GetLampState            = m_loader.optional<GetLampStateFn>("GetLampState");
    SetState                = m_loader.optional<SetStateFn>("SetState");
    SetInfoType             = m_loader.optional<SetInfoTypeFn>("SetInfoType");

    if (m_loader.hasMissingSymbols()) {
        const QString missing = m_loader.missingSymbols().join(", ");
        log(QString("DevCtrl DLL missing required symbols: %1").arg(missing));
        qWarning() << "DevCtrl missing required symbols:" << missing;
        unload();
        return false;
    }

    if (GetFullDevCtrlVersion) {
        int fullDevCtrlVer[4] = {0, 0, 0, 0};
        if (GetFullDevCtrlVersion(nullptr, &fullDevCtrlVer[0], &fullDevCtrlVer[1], &fullDevCtrlVer[2], &fullDevCtrlVer[3])) {
            const QString ver = QString("DevCtrl version %1.%2.%3.%4")
                                    .arg(fullDevCtrlVer[0]).arg(fullDevCtrlVer[1])
                                    .arg(fullDevCtrlVer[2]).arg(fullDevCtrlVer[3]);
            qDebug() << ver;
            log(ver);
        }
    }

    qDebug() << "DevCtrl DLL loaded:" << dllPath;
    return true;
}

bool DevCtrl::loadDevice(HWND hwnd, uint8_t comPort, const QString& deviceName, bool showWindow)
{
    if (m_deviceInitialized && FreeDevice)
        FreeDevice();
    m_deviceInitialized = false;

    const QString fullPath = QDir::toNativeSeparators(
        QCoreApplication::applicationDirPath() + "/Devctrl_" + deviceName + ".dll");

    if (!loadDll(fullPath))
        return false;

    if (!InitDeviceEx2) {
        qWarning() << "InitDeviceEx2 is not available in" << fullPath;
        log("InitDeviceEx2 is not available in " + fullPath);
        unload();
        return false;
    }

    m_deviceInitialized = InitDeviceEx2(hwnd, &comPort, nullptr, showWindow);
    if (!m_deviceInitialized)
        log(QString("InitDeviceEx2 failed for %1 on COM%2").arg(deviceName).arg(comPort));
    return m_deviceInitialized;
}

void DevCtrl::unload()
{
    InitDevice = nullptr;
    InitDeviceEx = nullptr;
    InitDeviceEx2 = nullptr;
    FreeDevice = nullptr;
    InitInstrument = nullptr;
    SetWaveLength = nullptr;
    GetWaveLength = nullptr;
    GetDispersion = nullptr;
    GetMinWLStep = nullptr;
    GetWLInRange = nullptr;
    GetWLInRangeEx = nullptr;
    OpenShutter = nullptr;
    CloseShutter = nullptr;
    GetShutterState = nullptr;
    SetShutterMode = nullptr;
    IsOperationFinished = nullptr;
    GetDeviceError = nullptr;
    CheckConnection = nullptr;
    CheckDevice = nullptr;
    GetActiveDevice = nullptr;
    GetDeviceName = nullptr;
    GetSupportedDevicesCount = nullptr;
    GetDeviceInfo = nullptr;
    GetConfigInfo = nullptr;
    GetDevicePurpose = nullptr;
    SetTurret = nullptr;
    GetTurretPos = nullptr;
    GetTurretPosName = nullptr;
    GetCurGratingParam = nullptr;
    GetCurGratingParamEx = nullptr;
    GetGratingsCount = nullptr;
    GetGratingInformation = nullptr;
    IsEchelleGrating = nullptr;
    SetResetGrating = nullptr;
    SetFilter = nullptr;
    SetFilterNum = nullptr;
    GetFilter = nullptr;
    GetFilterNum = nullptr;
    GetFilterCaption = nullptr;
    GetFilterControlState = nullptr;
    SetFilterControl = nullptr;
    SetMirror = nullptr;
    GetMirrorPos = nullptr;
    GetMirrorPosName = nullptr;
    SetSlitWidth = nullptr;
    GetSlitWidth = nullptr;
    SetTurnSlit = nullptr;
    GetTurnSlit = nullptr;
    SetTurnSlitControlMode = nullptr;
    GetTurnSlitControlMode = nullptr;
    SetDigitPosValue = nullptr;
    GetDigitPosValue = nullptr;
    SetDigitPosExValue = nullptr;
    GetDigitPosExValue = nullptr;
    GetDigitPosExCorrection = nullptr;
    SetMultiPosDev = nullptr;
    GetMultiPosDev = nullptr;
    MoveBySteps = nullptr;
    GetNumSteps = nullptr;
    GetNumStepsEx = nullptr;
    StepByStep = nullptr;
    SetReset = nullptr;
    SetResetEx = nullptr;
    SetPreviousPosition = nullptr;
    MakeScan = nullptr;
    QueryData = nullptr;
    ReadBuffer = nullptr;
    GetMeasuredValue = nullptr;
    GetRange = nullptr;
    GetDevCtrlVersion = nullptr;
    GetFullDevCtrlVersion = nullptr;
    SetPermissionMessageBox = nullptr;
    WND_MSG_Register = nullptr;
    ShowDeviceWindow = nullptr;
    ShowDeviceWindowEx = nullptr;
    SetParentControl = nullptr;
    LockPanels = nullptr;
    MoveDeviceEnabled = nullptr;
    ShowConfig = nullptr;
    SendByteToCOM = nullptr;
    GetSubDevicesCount = nullptr;
    GetGratingMechanismCount = nullptr;
    GetGratingMechanismName = nullptr;
    GetLampState = nullptr;
    SetState = nullptr;
    SetInfoType = nullptr;

    m_loader.unload();
}

static void fileLog(const QString& msg)
{
    QFile f(QCoreApplication::applicationDirPath() + QStringLiteral("/readall.log"));
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream ts(&f);
        ts << QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz"))
           << "  " << msg << "\n";
        ts.flush();
        f.flush();
    }
}

QVariantMap DevCtrl::getSpectrDeviceCfg()
{
    QVariantMap cfg;
    long filtrNum = 0;
    long lTurretPos = 0;
    long mirrorPos = 0;
    float slLengthWave = 0.0f;
    float slWidth1 = 0.0f;
    float slWidth2 = 0.0f;
    uint8_t filterMode = 0;
    uint8_t shutterState = 0;
    char turretName[128] = {0};
    char filtrName[128] = {0};

    auto step = [&](const QString& s) {
        log(s);
        fileLog(s);
    };

    step(QStringLiteral("--- Read start ---"));

    // 1. Current turret position: 1-based device value 1..4 (not a panel constant)
    bool turretOk = false;
    if (GetTurretPos) {
        turretOk = GetTurretPos(PANEL_TURRET1, &lTurretPos);
        step(QString("GetTurretPos ok=%1 pos=%2").arg(turretOk).arg(lTurretPos));
    } else {
        step(QStringLiteral("GetTurretPos not available"));
    }

    if (GetTurretPosName && turretOk) {
        const bool nameOk = GetTurretPosName(PANEL_TURRET1, lTurretPos, turretName);
        step(QString("GetTurretPosName(pos=%1) ok=%2 name='%3'")
                 .arg(lTurretPos).arg(nameOk).arg(QString::fromLocal8Bit(turretName)));
    }

    // Current grating parameters (panel = PANEL_GRATING1 means the installed grating)
    if (GetCurGratingParam) {
        int lines = 0, blaze = 0;
        const bool ok = GetCurGratingParam(PANEL_GRATING1, &lines, &blaze);
        step(QString("GetCurGratingParam ok=%1 lines=%2 blaze=%3").arg(ok).arg(lines).arg(blaze));
    }

    // Wavelength of the installed grating: only PANEL_GRATING1 is accepted
    if (GetWaveLength && turretOk) {
        const bool ok = GetWaveLength(PANEL_GRATING1, &slLengthWave);
        step(QString("GetWaveLength(PANEL_GRATING1) ok=%1 WL=%2").arg(ok).arg(slLengthWave));
    }

    if (GetFilter) //filter wheel
    {
    bool ok = false;

    ok = GetFilter(PANEL_FILTER1, &filtrNum);

    ok = GetFilterCaption(PANEL_FILTER1,1,filtrName);
    ok = GetFilterCaption(PANEL_FILTER1,2,filtrName);
    ok = GetFilterCaption(PANEL_FILTER1,3,filtrName);
    ok = GetFilterCaption(PANEL_FILTER1,4,filtrName);
    }
    step(QString("GetFilter = %1").arg(filtrNum));

    if (GetFilterControlState)
    {
        filterMode = GetFilterControlState(PANEL_FILTER1);
        filterMode = GetFilterControlState(PANEL_FILTER2);
        filterMode = GetFilterControlState(PANEL_FILTER3);
        filterMode = GetFilterControlState(PANEL_FILTER4);
        filterMode = GetFilterControlState(0);
        filterMode = GetFilterControlState(2);
        filterMode = GetFilterControlState(3);
        filterMode = GetFilterControlState(4);
    }

    if (GetShutterState)
        shutterState = GetShutterState(PANEL_SHUTTER1);

    if (GetSlitWidth) {
        const bool ok1 = GetSlitWidth(PANEL_SLIT1, &slWidth1);
        const bool ok2 = GetSlitWidth(PANEL_SLIT2, &slWidth2);
        step(QString("GetSlitWidth SLIT1 ok=%1 width=%2 um").arg(ok1).arg(slWidth1));
        step(QString("GetSlitWidth SLIT2 ok=%1 width=%2 um").arg(ok2).arg(slWidth2));
    }
    if (GetMirrorPos)
        GetMirrorPos(PANEL_MIRROR1, &mirrorPos);
    step(QString("GetMirrorPos = %1").arg(mirrorPos));

    cfg["WL"]        = slLengthWave;
    cfg["GR"]        = static_cast<int>(lTurretPos);
    cfg["FLTR"]      = static_cast<int>(filtrNum);
    cfg["FLTRAUTO"]  = filterMode;
    cfg["SHTR1"]     = shutterState;
    cfg["INSLIT1"]   = slWidth1;
    cfg["OUTSLIT2"]  = slWidth2;
    cfg["SLIT1"]     = slWidth1;
    cfg["SLIT2"]     = slWidth2;
    cfg["CURREXIT"]  = static_cast<int>(mirrorPos);

    step(QString("Read done: WL=%1 GR=%2").arg(slLengthWave).arg(lTurretPos));
    return cfg;
}


bool DevCtrl::readTurretPos(long* pos)
{
    if (!GetTurretPos) {
        log("ERROR GetTurretPos not available");
        return false;
    }
    return GetTurretPos(PANEL_TURRET1, pos);
}

bool DevCtrl::setWL(float wl, int pos, bool resgo)
{
    logCmd("setWL", QString("wl=%1 pos=%2 resgo=%3").arg(wl).arg(pos).arg(resgo));

    long turretPos = pos;
    if (pos == 0 && !readTurretPos(&turretPos))
        return false;
    const long panel = gratingPanelFromPos(turretPos);
    if (panel == 0) {
        log(QString("ERROR setWL: invalid grating position %1").arg(turretPos));
        return false;
    }

    if (!SetWaveLength) {
        log("ERROR setWL: SetWaveLength not available");
        return false;
    }

    const bool ok = SetWaveLength(PANEL_GRATING1, wl, resgo);
    logResult("setWL", ok);
    return ok;
}

bool DevCtrl::checkConnection()
{
    if (!CheckConnection) {
        log("ERROR checkConnection: CheckConnection not available");
        return false;
    }
    return CheckConnection();
}

bool DevCtrl::getWaveLength(int pos, float* wavelength)
{
    if (!wavelength)
        return false;
    if (!GetWaveLength) {
        log("ERROR getWaveLength: GetWaveLength not available");
        return false;
    }

    // The library returns the wavelength of the installed grating only.
    if (pos != 0) {
        long turretPos = 0;
        if (!readTurretPos(&turretPos))
            return false;
        if (turretPos != pos) {
            log(QString("ERROR getWaveLength: grating %1 is not installed (current %2)").arg(pos).arg(turretPos));
            return false;
        }
    }

    return GetWaveLength(PANEL_GRATING1, wavelength);
}

bool DevCtrl::getDispersion(int pos, float* nmPerPixel)
{
    if (!nmPerPixel)
        return false;
    if (!GetDispersion) {
        log("ERROR getDispersion: GetDispersion not available");
        return false;
    }

    long turretPos = pos;
    if (pos == 0 && !readTurretPos(&turretPos))
        return false;
    const long panel = gratingPanelFromPos(turretPos);
    if (panel == 0) {
        log(QString("ERROR getDispersion: invalid grating position %1").arg(turretPos));
        return false;
    }

    const bool ok = GetDispersion(panel, nmPerPixel);
    logResult("getDispersion", ok);
    return ok;
}

bool DevCtrl::setTurret(int pos)
{
    logCmd("setTurret", QString("pos=%1").arg(pos));

    if (!SetTurret) {
        log("ERROR setTurret: SetTurret not available");
        return false;
    }
    if (pos < 1) {
        log(QString("ERROR setTurret: invalid grating position %1").arg(pos));
        return false;
    }

    const bool ok = SetTurret(PANEL_TURRET1, pos);
    logResult("setTurret", ok);
    return ok;
}

bool DevCtrl::setFilter(int filterIdx, int pos)
{
    logCmd("setFilter", QString("idx=%1 pos=%2").arg(filterIdx).arg(pos));

    int64_t panel = PANEL_FILTER1;
    switch (filterIdx) {
    case 0: panel = PANEL_FILTER1; break;
    case 1: panel = PANEL_FILTER2; break;
    case 2: panel = PANEL_FILTER3; break;
    case 3: panel = PANEL_FILTER4; break;
    default:
        log(QString("ERROR setFilter: unknown filter index %1").arg(filterIdx));
        return false;
    }

    if (!SetFilter) {
        log("ERROR setFilter: SetFilter not available");
        return false;
    }

    if (pos < 1) {
        log(QString("ERROR setFilter: invalid filter position %1").arg(pos));
        return false;
    }
    const bool ok = SetFilter(panel, pos);
    logResult("setFilter", ok);
    return ok;
}

bool DevCtrl::setFilterAuto(int filterIdx, bool autoMode)
{
    logCmd("setFilterAuto", QString("idx=%1 auto=%2").arg(filterIdx).arg(autoMode));

    int64_t panel = PANEL_FILTER1;
    switch (filterIdx) {
    case 0: panel = PANEL_FILTER1; break;
    case 1: panel = PANEL_FILTER2; break;
    default:
        log(QString("ERROR setFilterAuto: unknown filter index %1").arg(filterIdx));
        return false;
    }

    if (!SetFilterControl) {
        log("ERROR setFilterAuto: SetFilterControl not available");
        return false;
    }

    SetFilterControl(PANEL_FILTER2, (autoMode ? FC_AUTO : FC_MANUAL));
    //SetFilterControl(PANEL_FILTER2, 0x00);  // без каста
    logResult("setFilterAuto", true);
    return true;
}

bool DevCtrl::setShutter(int shutterIdx, bool open)
{
    logCmd("setShutter", QString("idx=%1 %2").arg(shutterIdx).arg(open ? "OPEN" : "CLOSE"));

    int64_t panel = PANEL_SHUTTER1;
    switch (shutterIdx) {
    case 0: panel = PANEL_SHUTTER1; break;
    case 1: panel = PANEL_SHUTTER2; break;
    case 2: panel = PANEL_SHUTTER3; break;
    case 3: panel = PANEL_SHUTTER4; break;
    default:
        log(QString("ERROR setShutter: unknown shutter index %1").arg(shutterIdx));
        return false;
    }

    bool ok = false;
    if (open) {
        if (!OpenShutter) {
            log("ERROR setShutter: OpenShutter not available");
            return false;
        }
        ok = OpenShutter(panel, true);
    } else {
        if (!CloseShutter) {
            log("ERROR setShutter: CloseShutter not available");
            return false;
        }
        ok = CloseShutter(panel, true);
    }

    logResult("setShutter", ok);
    return ok;
}

bool DevCtrl::setSlitWidth(int slitIdx, float width)
{
    logCmd("setSlitWidth", QString("idx=%1 width=%2").arg(slitIdx).arg(width));

    int64_t panel = PANEL_SLIT1;
    switch (slitIdx) {
    case 0: panel = PANEL_SLIT1; break;
    case 1: panel = PANEL_SLIT2; break;
    case 2: panel = PANEL_SLIT3; break;
    case 3: panel = PANEL_SLIT4; break;
    default:
        log(QString("ERROR setSlitWidth: unknown slit index %1").arg(slitIdx));
        return false;
    }

    if (!SetSlitWidth) {
        log("ERROR setSlitWidth: SetSlitWidth not available");
        return false;
    }

    // IsSpectralWidth=false → geometric width in um (docs default)
    const bool ok = SetSlitWidth(panel, width, false);
    logResult("setSlitWidth", ok);
    return ok;
}

bool DevCtrl::setMirror(int mirrorIdx, int pos)
{
    logCmd("setMirror", QString("idx=%1 pos=%2").arg(mirrorIdx).arg(pos));

    int64_t panel = PANEL_MIRROR1;
    switch (mirrorIdx) {
    case 0: panel = PANEL_MIRROR1; break;
    case 1: panel = PANEL_MIRROR2; break;
    case 2: panel = PANEL_MIRROR3; break;
    case 3: panel = PANEL_MIRROR4; break;
    default:
        log(QString("ERROR setMirror: unknown mirror index %1").arg(mirrorIdx));
        return false;
    }

    if (!SetMirror) {
        log("ERROR setMirror: SetMirror not available");
        return false;
    }

    if (pos < 1) {
        log(QString("ERROR setMirror: invalid mirror position %1").arg(pos));
        return false;
    }
    const bool ok = SetMirror(panel, pos);
    logResult("setMirror", ok);
    return ok;
}

bool DevCtrl::waitForDevice(int timeoutMs)
{
    if (!IsOperationFinished) {
        log("ERROR waitForDevice: IsOperationFinished not available");
        return false;
    }

    QElapsedTimer t;
    t.start();
    while (t.elapsed() < timeoutMs) {
        if (IsOperationFinished()) {
            log(QString("waitForDevice finished in %1 ms").arg(t.elapsed()));
            return true;
        }
        QThread::msleep(50);
    }

    log(QString("ERROR waitForDevice timeout after %1 ms").arg(timeoutMs));
    return false;
}

int DevCtrl::getActiveDevice()
{
    return GetActiveDevice ? GetActiveDevice() : -1;
}

bool DevCtrl::getDeviceInfo(char* name, unsigned long* id)
{
    return GetDeviceInfo ? GetDeviceInfo(name, id) : false;
}

bool DevCtrl::getConfigInfo(char* name, long* sn)
{
    return GetConfigInfo ? GetConfigInfo(name, sn) : false;
}

uint8_t DevCtrl::getDeviceError()
{
    return GetDeviceError ? GetDeviceError() : 0;
}

void DevCtrl::showDeviceWindowEx(int64_t panel)
{
    if (ShowDeviceWindowEx)
        ShowDeviceWindowEx(panel);
    else
        log("ERROR showDeviceWindowEx: not available");
}
