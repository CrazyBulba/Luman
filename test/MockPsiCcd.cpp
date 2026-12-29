#include "MockPsiCcd.h"
#include <QDebug>
#include <QThread>
#include <cstring>
#include <cstdlib>

static bool  g_inited = false;
static long  g_deviceId = 1;
static double g_gain = 1.0;
static double g_offset = 0.0;
static int   g_temp = -70;
static bool  g_cooling = false;
static uint16_t g_fakeFrame[1024];

static void fillFakeFrame()
{
    for (int i = 0; i < 1024; ++i) {
        // простой "спектр": чтобы график был не пустой
        g_fakeFrame[i] = static_cast<uint16_t>(500 + (i % 200) * 10 + (rand() % 50));
    }
}

bool __stdcall psiccd2_Init(const char* ip)
{
    qDebug() << "[MOCK CCD] Init" << (ip ? ip : "null");
    g_inited = true;
    fillFakeFrame();
    return true;
}

long __stdcall psiccd2_GetDevCount(long* devCount)
{
    if (devCount) *devCount = 1;
    return 0;
}

long __stdcall psiccd2_OpenDevice(long, void* ctrl, void* cam)
{
    qDebug() << "[MOCK CCD] OpenDevice";
    // Minimal fill so callers reading width/height don't see garbage.
    // Layout matches TPSICameraInfoV2 / TPSIControllerInfoV2 (packed).
    if (ctrl) std::memset(ctrl, 0, 88);
    if (cam) {
        std::memset(cam, 0, 128);
        auto* p = static_cast<uint16_t*>(cam);
        p[0] = 1024; // wWidth
        p[1] = 1;    // wHeight (line sensor style)
    }
    return g_deviceId;
}

bool __stdcall psiccd2_CloseDevice(long)
{
    qDebug() << "[MOCK CCD] CloseDevice";
    return true;
}

const char* __stdcall psiccd2_GetLastError()
{
    return "MOCK: no error";
}

long __stdcall psiccd2_SetParameters(long, TPSICameraParamsV2)
{
    qDebug() << "[MOCK CCD] SetParameters";
    return 0;
}

long __stdcall psiccd2_GetParameters(long, void*, void*)
{
    return 0;
}

long __stdcall psiccd2_SetGain(long, double value)
{
    g_gain = value;
    qDebug() << "[MOCK CCD] SetGain" << value;
    return 0;
}

long __stdcall psiccd2_GetGain(long, double* value)
{
    if (value) *value = g_gain;
    return 0;
}

long __stdcall psiccd2_SetOffset(long, double value)
{
    g_offset = value;
    return 0;
}

long __stdcall psiccd2_GetOffset(long, double* value)
{
    if (value) *value = g_offset;
    return 0;
}

long __stdcall psiccd2_SetCoolingOn(long, long temp)
{
    g_cooling = true;
    g_temp = static_cast<int>(temp);
    qDebug() << "[MOCK CCD] Cooling ON, target" << temp;
    return 0;
}

long __stdcall psiccd2_SetCoolingOff(long)
{
    g_cooling = false;
    qDebug() << "[MOCK CCD] Cooling OFF";
    return 0;
}

long __stdcall psiccd2_GetCameraState(long, void* state, void*)
{
    if (state) std::memset(state, 0, 64);
    qDebug() << "[MOCK CCD] GetCameraState";
    return 0;
}

long __stdcall psiccd2_GetRegions(long, long* regCount, void* regions)
{
    if (regCount) *regCount = 1;
    if (regions) std::memset(regions, 0, 64);
    qDebug() << "[MOCK CCD] GetRegions";
    return 0;
}

long __stdcall psiccd2_SetAcqMode(long, long* frames, long* mode)
{
    qDebug() << "[MOCK CCD] SetAcqMode frames=" << (frames ? *frames : -1)
             << "mode=" << (mode ? *mode : -1);
    return 0;
}

long __stdcall psiccd2_StartWaitMeasure(long, long* frames, long* frameSize)
{
    qDebug() << "[MOCK CCD] StartWaitMeasure";
    if (frames) *frames = 1;
    if (frameSize) *frameSize = 1024 * sizeof(uint16_t);
    QThread::msleep(100);
    return 0;
}

long __stdcall psiccd2_GetData(long, long, long, uint16_t, void** data)
{
    if (data) {
        *data = g_fakeFrame;
    }
    qDebug() << "[MOCK CCD] GetData -> fake frame";
    return 0;
}

long __stdcall psiccd2_AbortScan(long)
{
    qDebug() << "[MOCK CCD] AbortScan";
    return 0;
}

// Алиасы без префикса
bool __stdcall Init(const char* ip) { return psiccd2_Init(ip); }
long __stdcall OpenDevice(long n, void* c, void* cam) { return psiccd2_OpenDevice(n, c, cam); }
long __stdcall GetData(long id, long f, long r, uint16_t b, void** d) { return psiccd2_GetData(id, f, r, b, d); }
