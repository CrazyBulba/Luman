#ifndef DEVCTRL_CONSTANTS_H
#define DEVCTRL_CONSTANTS_H

#pragma once

#include <windows.h>
#include <cstdint>

// ===== Panel IDs =====
constexpr int64_t PANEL_ALL         = 0;
constexpr int64_t PANEL_GRATING1    = 1;
constexpr int64_t PANEL_GRATING2    = 2;
constexpr int64_t PANEL_GRATING3    = 4;
constexpr int64_t PANEL_GRATING4    = 8;
constexpr int64_t PANEL_SLIT1       = 16;
constexpr int64_t PANEL_SLIT2       = 32;
constexpr int64_t PANEL_SLIT3       = 64;
constexpr int64_t PANEL_SLIT4       = 128;
constexpr int64_t PANEL_TURNSLIT1   = 256;
constexpr int64_t PANEL_TURNSLIT2   = 512;
constexpr int64_t PANEL_TURRET1     = 1024;
constexpr int64_t PANEL_TURRET2     = 2048;
constexpr int64_t PANEL_SHUTTER1    = 4096;
constexpr int64_t PANEL_SHUTTER2    = 8192;
constexpr int64_t PANEL_SHUTTER3    = 16384;
constexpr int64_t PANEL_SHUTTER4    = 32768;
constexpr int64_t PANEL_FILTER1     = 65536;
constexpr int64_t PANEL_FILTER2     = 131072;
constexpr int64_t PANEL_FILTER3     = 262144;
constexpr int64_t PANEL_FILTER4     = 524288;
constexpr int64_t PANEL_MIRROR1     = 1048576;
constexpr int64_t PANEL_MIRROR2     = 2097152;
constexpr int64_t PANEL_MIRROR3     = 4194304;
constexpr int64_t PANEL_MIRROR4     = 8388608;

constexpr int64_t PANEL_MULTIPOS1   = 67108864;
constexpr int64_t PANEL_MULTIPOS2   = 134217728;
constexpr int64_t PANEL_MULTIPOS3   = 268435456;
constexpr int64_t PANEL_MULTIPOS4   = 536870912;

constexpr int64_t PANEL_DIGITPOS1   = 2147483648LL;
constexpr int64_t PANEL_DIGITPOS2   = 4294967296LL;
constexpr int64_t PANEL_DIGITPOS3   = 8589934592LL;
constexpr int64_t PANEL_DIGITPOS4   = 17179869184LL;
constexpr int64_t PANEL_DIGITPOS5   = 34359738368LL;
constexpr int64_t PANEL_DIGITPOS6   = 68719476736LL;
constexpr int64_t PANEL_DIGITPOS7   = 137438953472LL;
constexpr int64_t PANEL_DIGITPOS8   = 274877906944LL;

constexpr int64_t PANEL_BISTABLE1   = 549755813888LL;
constexpr int64_t PANEL_BISTABLE2   = 1099511627776LL;

constexpr int64_t PANEL_QUERY1      = 8796093022208LL;
constexpr int64_t PANEL_QUERY2      = 17592186044416LL;
constexpr int64_t PANEL_QUERY3      = 35184372088832LL;
constexpr int64_t PANEL_QUERY4      = 70368744177664LL;

constexpr int64_t PANEL_DIGITPOSEX1 = 140737488355328LL;
constexpr int64_t PANEL_DIGITPOSEX2 = 281474976710656LL;
constexpr int64_t PANEL_DIGITPOSEX3 = 562949953421312LL;
constexpr int64_t PANEL_DIGITPOSEX4 = 1125899906842624LL;

// ===== Subdevice types =====
constexpr int SDT_GRATING        = 1;
constexpr int SDT_TURRET         = 2;
constexpr int SDT_SLIT           = 3;
constexpr int SDT_TURNSLIT       = 4;
constexpr int SDT_SHUTTER        = 5;
constexpr int SDT_MIRROR         = 6;
constexpr int SDT_FILTER         = 7;
constexpr int SDT_DOUBLEFILTER   = 8;
constexpr int SDT_MULTIPOS       = 9;
constexpr int SDT_DIGITPOS       = 10;
constexpr int SDT_BISTABLEDEVICE = 11;
constexpr int SDT_QUERYDEVICE    = 12;
constexpr int SDT_DIGITPOSEX     = 13;

// ===== Status / Error codes =====
constexpr uint8_t ALL_OK              = 0;
constexpr uint8_t RECEIVING_DATA      = 1;
constexpr uint8_t PREVIOUSPOS_NEED    = 2;
constexpr uint8_t DEVICE_NOTFOUND     = 6;
constexpr uint8_t ERROR_OVERFULL      = 7;
constexpr uint8_t ERROR_SYMBOLFAULT   = 8;
constexpr uint8_t ERROR_OVERTIME      = 9;
constexpr uint8_t ERROR_INTERFACE     = 10;
constexpr uint8_t ERROR_HARDWARE      = 11;
constexpr uint8_t ERROR_STEPMOTOR     = 12;
constexpr uint8_t ERROR_UNKNOWNSYMBOL = 13;
constexpr uint8_t ERROR_UNKNOWNERROR  = 14;
constexpr uint8_t ERROR_READTIMEOUT   = 15;
constexpr uint8_t ERROR_WRITETIMEOUT  = 16;
constexpr uint8_t ERROR_RECEIVEDCODE  = 17;
constexpr uint8_t ERROR_DEVICENOTREADY= 18;
constexpr uint8_t ERROR_NOTCONNECT    = 19;
constexpr uint8_t ERROR_INIZIALIZE    = 20;
constexpr uint8_t ERROR_UNKNOWNPORT   = 21;
constexpr uint8_t ERROR_CONVERTATION  = 22;
constexpr uint8_t ERROR_INCORRECTPARAM= 23;
constexpr uint8_t ERROR_UNKNOWNDEVICE = 24;
constexpr uint8_t ERROR_RANGE         = 25;
constexpr uint8_t ERROR_RESET         = 26;
constexpr uint8_t ERROR_MEMORY        = 27;

constexpr int STATE_ON   = 1;
constexpr int STATE_OFF  = -1;

constexpr uint8_t SHUTTER_OPEN  = 3;
constexpr uint8_t SHUTTER_CLOSE = 4;

// Filter control modes (SDK: FC_AUTO=0, FC_MANUAL=1)
constexpr uint8_t FC_AUTO   = 0;
constexpr uint8_t FC_MANUAL = 1;

#endif // DEVCTRL_CONSTANTS_H
