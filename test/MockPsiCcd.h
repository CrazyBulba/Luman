#pragma once
#include <windows.h>
#include <cstdint>
#include "../ccd/ccd_structures.h"

// Основные функции psi_ccd2.dll (имена как в Pascal SDK)
extern "C" {

__declspec(dllexport) bool __stdcall psiccd2_Init(const char* ipAddress);
__declspec(dllexport) long __stdcall psiccd2_GetDevCount(long* devCount);
__declspec(dllexport) long __stdcall psiccd2_OpenDevice(long devNum, void* ctrl, void* cam);
__declspec(dllexport) bool __stdcall psiccd2_CloseDevice(long id);
__declspec(dllexport) const char* __stdcall psiccd2_GetLastError();

__declspec(dllexport) long __stdcall psiccd2_SetParameters(long id, TPSICameraParamsV2 params);
__declspec(dllexport) long __stdcall psiccd2_GetParameters(long id, void* camParams, void* scanParams);

__declspec(dllexport) long __stdcall psiccd2_SetGain(long id, double value);
__declspec(dllexport) long __stdcall psiccd2_GetGain(long id, double* value);
__declspec(dllexport) long __stdcall psiccd2_SetOffset(long id, double value);
__declspec(dllexport) long __stdcall psiccd2_GetOffset(long id, double* value);

__declspec(dllexport) long __stdcall psiccd2_SetCoolingOn(long id, long temp);
__declspec(dllexport) long __stdcall psiccd2_SetCoolingOff(long id);

__declspec(dllexport) long __stdcall psiccd2_GetCameraState(long id, void* cameraState, void* extra);
__declspec(dllexport) long __stdcall psiccd2_GetRegions(long id, long* regCount, void* regions);
__declspec(dllexport) long __stdcall psiccd2_SetAcqMode(long id, long* framesToRead, long* mode);

__declspec(dllexport) long __stdcall psiccd2_StartWaitMeasure(long id, long* framesToRead, long* frameSize);
__declspec(dllexport) long __stdcall psiccd2_GetData(long id, long frame, long region, uint16_t bits, void** data);
__declspec(dllexport) long __stdcall psiccd2_AbortScan(long id);

// Альтернативные имена (без префикса) — на случай если resolve без psiccd2_
__declspec(dllexport) bool __stdcall Init(const char* ipAddress);
__declspec(dllexport) long __stdcall OpenDevice(long devNum, void* ctrl, void* cam);
__declspec(dllexport) long __stdcall GetData(long id, long frame, long region, uint16_t bits, void** data);

}