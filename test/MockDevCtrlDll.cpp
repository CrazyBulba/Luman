#include "MockDevCtrlDll.h"
#include <QDebug>
#include <QThread>
#include <cstring>

static float g_wl = 500.0f;
static int   g_grating = 1;
static int   g_filter = 1;
static bool  g_shutter = false;
static float g_slit = 100.0f;
static int   g_mirror = 1;
static bool  g_busy = false;
static int   g_deviceType = 18; // DM160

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

bool __stdcall SetWaveLength(long, float WL, bool)
{
    qDebug() << "[MOCK DevCtrl] SetWaveLength" << WL;
    g_wl = WL;
    g_busy = true;
    QThread::msleep(200);
    g_busy = false;
    return true;
}

bool __stdcall GetWaveLength(long, float* WL)
{
    if (WL) *WL = g_wl;
    return true;
}

bool __stdcall SetTurret(long, long Position)
{
    qDebug() << "[MOCK DevCtrl] SetTurret" << Position;
    g_grating = static_cast<int>(Position);
    g_busy = true;
    QThread::msleep(400);
    g_busy = false;
    return true;
}

bool __stdcall GetTurretPos(long, long* Position)
{
    if (Position) *Position = g_grating;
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
    if (FilterIndex) *FilterIndex = g_filter;
    return true;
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

bool __stdcall SetSlitWidth(long, float Width, bool)
{
    qDebug() << "[MOCK DevCtrl] SetSlitWidth" << Width;
    g_slit = Width;
    return true;
}

bool __stdcall GetSlitWidth(long, float* Width)
{
    if (Width) *Width = g_slit;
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
    if (Position) *Position = g_mirror;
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
    if (DeviceName) {
        strcpy(DeviceName, "MOCK-DM160");
    }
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