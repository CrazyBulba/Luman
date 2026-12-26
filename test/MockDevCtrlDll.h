#pragma once
#include <windows.h>
#include <cstdint>

// Константы дублируем здесь, чтобы мок был самостоятельным
constexpr int64_t PANEL_GRATING1 = 1;
constexpr int64_t PANEL_GRATING2 = 2;
constexpr int64_t PANEL_GRATING3 = 4;
constexpr int64_t PANEL_GRATING4 = 8;
constexpr int64_t PANEL_TURRET1  = 1024;
constexpr int64_t PANEL_SHUTTER1 = 4096;
constexpr int64_t PANEL_FILTER1  = 65536;
constexpr int64_t PANEL_SLIT1    = 16;
constexpr int64_t PANEL_SLIT2    = 32;
constexpr int64_t PANEL_MIRROR1  = 1048576;

constexpr uint8_t ALL_OK = 0;
constexpr uint8_t SHUTTER_OPEN  = 3;
constexpr uint8_t SHUTTER_CLOSE = 4;
constexpr uint8_t FC_AUTO   = 1;
constexpr uint8_t FC_MANUAL = 0;

extern "C" {

__declspec(dllexport) bool __stdcall InitDeviceEx2(HWND hAppWnd, uint8_t* ComPort, const char* FilePath, bool IsShowDialog);
__declspec(dllexport) void __stdcall FreeDevice();
__declspec(dllexport) bool __stdcall SetWaveLength(long Panel, float WL, bool IsReset);
__declspec(dllexport) bool __stdcall GetWaveLength(long Panel, float* WL);
__declspec(dllexport) bool __stdcall SetTurret(long Panel, long Position);
__declspec(dllexport) bool __stdcall GetTurretPos(long Panel, long* Position);
__declspec(dllexport) bool __stdcall GetTurretPosName(long Panel, long Position, char* Name);
__declspec(dllexport) bool __stdcall GetCurGratingParam(long Panel, int* a, int* b);
__declspec(dllexport) bool __stdcall SetFilter(long Panel, long FilterIndex);
__declspec(dllexport) bool __stdcall GetFilter(long Panel, long* FilterIndex);
__declspec(dllexport) void __stdcall SetFilterControl(long Panel, uint8_t Mode);
__declspec(dllexport) uint8_t __stdcall GetFilterControlState(long Panel);
__declspec(dllexport) bool __stdcall OpenShutter(long Panel, bool NotIsActive);
__declspec(dllexport) bool __stdcall CloseShutter(long Panel, bool NotIsActive);
__declspec(dllexport) uint8_t __stdcall GetShutterState(long Panel);
__declspec(dllexport) bool __stdcall SetSlitWidth(long Panel, float Width, bool IsSpectralWidth);
__declspec(dllexport) bool __stdcall GetSlitWidth(long Panel, float* Width);
__declspec(dllexport) bool __stdcall SetMirror(long Panel, long Position);
__declspec(dllexport) bool __stdcall GetMirrorPos(long Panel, long* Position);
__declspec(dllexport) bool __stdcall IsOperationFinished();
__declspec(dllexport) uint8_t __stdcall GetDeviceError();
__declspec(dllexport) int __stdcall GetActiveDevice();
__declspec(dllexport) bool __stdcall GetConfigInfo(char* DeviceName, long* SN);
__declspec(dllexport) void __stdcall ShowDeviceWindowEx(int64_t Panel);
__declspec(dllexport) bool __stdcall GetFullDevCtrlVersion(const char* dir, int* maj, int* min, int* rel, int* bld);

}
