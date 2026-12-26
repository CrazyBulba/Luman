#include "MockDevCtrlDll.h"
#include <QDebug>
#include <QThread>
#include <cstring>

// 1-based grating index (1..4), matches GetTurretPos / SetTurret on the real DLL
static int   g_grating = 1;
static float g_wl[5]   = {0, 500.0f, 600.0f, 532.0f, 800.0f}; // index 1..4
static int   g_filter  = 1;
static uint8_t g_filterMode = FC_MANUAL;
static bool  g_shutter = false;
static float g_slit1   = 2000.0f; // um
static float g_slit2   = 500.0f;  // um
static int   g_mirror  = 1;
static bool  g_busy    = false;
static int   g_deviceType = 18; // DM160

static const char* gratingName(int idx)
{
    switch (idx) {
    case 1: return "1200;280";
    case 2: return "1200;750";
    case 3: return "1200;500";
    case 4: return "400;1200";
    default: return "";
    }
}

// Panel mask (1,2,4,8) or raw index (1..4) → 1-based grating index
static int gratingFromArg(long arg)
{
    switch (arg) {
    case 1: return 1;          // PANEL_GRATING1 or index 1
    case 2: return 2;          // PANEL_GRATING2 or index 2
    case 4: return 3;          // PANEL_GRATING3
    case 8: return 4;          // PANEL_GRATING4
    case 3: return 3;          // raw index 3
    default:
        if (arg >= 1 && arg <= 4) return static_cast<int>(arg);
        return g_grating;
    }
}

bool __stdcall InitDeviceEx2(HWND, uint8_t* port, const char*, bool)
{
    qDebug() << "[MOCK DevCtrl] InitDeviceEx2, port =" << (port ? *port : 0);
    g_busy = false;
    return true;
}

void __stdcall FreeDevice()
{
    qDebug() << "[MOCK DevCtrl] FreeDevice";
}

bool __stdcall SetWaveLength(long Panel, float WL, bool)
{
    const int g = gratingFromArg(Panel);
    qDebug() << "[MOCK DevCtrl] SetWaveLength panel=" << Panel << "grating=" << g << "WL=" << WL;
    g_wl[g] = WL;
    g_grating = g;
    g_busy = true;
    QThread::msleep(200);
    g_busy = false;
    return true;
}

bool __stdcall GetWaveLength(long Panel, float* WL)
{
    const int g = gratingFromArg(Panel);
    if (WL) *WL = g_wl[g];
    qDebug() << "[MOCK DevCtrl] GetWaveLength arg=" << Panel << "grating=" << g << "WL=" << g_wl[g];
    return true;
}

bool __stdcall SetTurret(long, long Position)
{
    qDebug() << "[MOCK DevCtrl] SetTurret" << Position;
    if (Position >= 1 && Position <= 4)
        g_grating = static_cast<int>(Position);
    g_busy = true;
    QThread::msleep(400);
    g_busy = false;
    return true;
}

bool __stdcall GetTurretPos(long, long* Position)
{
    if (Position) *Position = g_grating;   // 1-based
    return true;
}

bool __stdcall GetTurretPosName(long, long Position, char* Name)
{
    if (!Name) return false;
    const char* n = gratingName(static_cast<int>(Position));
    std::strncpy(Name, n, 127);
    Name[127] = '\0';
    qDebug() << "[MOCK DevCtrl] GetTurretPosName pos=" << Position << "name=" << n;
    return Position >= 1 && Position <= 4;
}

bool __stdcall GetCurGratingParam(long, int* a, int* b)
{
    if (a) *a = g_grating;
    if (b) *b = 1200;
    return true;
}

bool __stdcall SetFilter(long, long FilterIndex)
{
    qDebug() << "[MOCK DevCtrl] SetFilter" << FilterIndex;
    g_filter = static_cast<int>(FilterIndex);
    return true;
}

bool __stdcall GetFilter(long, long* FilterIndex)
{
    if (FilterIndex) *FilterIndex = g_filter;  // 1-based
    return true;
}

void __stdcall SetFilterControl(long, uint8_t Mode)
{
    qDebug() << "[MOCK DevCtrl] SetFilterControl" << Mode;
    g_filterMode = Mode;
}

uint8_t __stdcall GetFilterControlState(long)
{
    return g_filterMode;
}

bool __stdcall OpenShutter(long, bool)
{
    qDebug() << "[MOCK DevCtrl] OpenShutter";
    g_shutter = true;
    return true;
}

bool __stdcall CloseShutter(long, bool)
{
    qDebug() << "[MOCK DevCtrl] CloseShutter";
    g_shutter = false;
    return true;
}

uint8_t __stdcall GetShutterState(long)
{
    return g_shutter ? SHUTTER_OPEN : SHUTTER_CLOSE;
}

bool __stdcall SetSlitWidth(long Panel, float Width, bool IsSpectral)
{
    qDebug() << "[MOCK DevCtrl] SetSlitWidth panel=" << Panel
             << "width=" << Width << "spectral=" << IsSpectral;
    if (Panel == PANEL_SLIT2)
        g_slit2 = Width;
    else
        g_slit1 = Width;
    return true;
}

bool __stdcall GetSlitWidth(long Panel, float* Width)
{
    if (!Width) return false;
    *Width = (Panel == PANEL_SLIT2) ? g_slit2 : g_slit1;
    return true;
}

bool __stdcall SetMirror(long, long Position)
{
    qDebug() << "[MOCK DevCtrl] SetMirror" << Position;
    g_mirror = static_cast<int>(Position);
    return true;
}

bool __stdcall GetMirrorPos(long, long* Position)
{
    if (Position) *Position = g_mirror;  // 1-based
    return true;
}

bool __stdcall IsOperationFinished()
{
    return !g_busy;
}

uint8_t __stdcall GetDeviceError()
{
    return ALL_OK;
}

int __stdcall GetActiveDevice()
{
    return g_deviceType;
}

bool __stdcall GetConfigInfo(char* DeviceName, long* SN)
{
    if (DeviceName)
        std::strcpy(DeviceName, "MOCK-DM160");
    if (SN) *SN = 99999;
    return true;
}

void __stdcall ShowDeviceWindowEx(int64_t)
{
    qDebug() << "[MOCK DevCtrl] ShowDeviceWindowEx";
}

bool __stdcall GetFullDevCtrlVersion(const char*, int* maj, int* min, int* rel, int* bld)
{
    if (maj) *maj = 2;
    if (min) *min = 1;
    if (rel) *rel = 0;
    if (bld) *bld = 0;
    return true;
}
