#ifndef CCD_STRUCTURES_H
#define CCD_STRUCTURES_H

#include <cstdint>
#include "ccd_constants.h"

// Converted from PSI_CCD_Common2_u.pas
// Structures for PSI CCD controllers (binary layout preserved where packed)

#pragma pack(push, 1)

struct TPSICCDRegionV2 {
    uint16_t wLeft;          // 0
    uint16_t wTop;           // 2
    uint16_t wRight;         // 4
    uint16_t wBottom;        // 6
    uint16_t wRegionNumber;  // 8
    uint16_t wSUPixelHeight; // 10
    uint16_t wSUPixelWidth;  // 12
}; // 14 bytes

using TPSICCDRegionsV2 = TPSICCDRegionV2[PSI_RGN_MAX_COUNT]; // 112

struct TPSIControllerInfoV2 {
    int32_t  lOSMemory;          // 0  amount of memory in MB installed on controller PC-104
    uint32_t dwOSMajorVer;       // 4  version of OS on controller PC
    uint32_t dwOSMinorVer;       // 8
    uint32_t dwOSPlatform;       // 12
    uint16_t wSoftMajorVer;      // 16 version of PSIsoftware on controller Major
    uint16_t wSoftMinorVer;      // 18 Minor
    uint16_t wFPGAMajorVer;      // 20 FPGA Major version
    uint16_t wFPGAMinorVer;      // 22 FPGA Minor version
    char     szDeviceName[32];   // 24
    char     szSerial[32];       // 56
}; // 88

struct TPSICameraInfoV2 {
    uint16_t wWidth;             //  0 (should be > 0)
    uint16_t wHeight;            //  2 (should be > 0)
    uint16_t wReadoutSpeedCount; //  4 speed count (now can be from 1 to 8)
    uint16_t wCoolingType;       //  6 cooling type consts - PSI_CCD_COOLING_TYPE_*
    int32_t  lTempMin;           //  8 min possible temperature
    int32_t  lTempMax;           // 12 max possible temperature
    int32_t  ReadoutSpeeds[8];   // 16 array of predefined speeds
    double   dPxlWidth;          // 48 width of one pixel in mkm
    double   dPxlHeight;         // 52 height of one pixel in mkm
    uint16_t wMaxHBinning;       // 56 1 if there is no binning (2 for HS301)
    uint16_t wMaxVBinning;       // 58 1 if there is no binning (1 for HS301)
    uint16_t wRegionsCount;      // 60 1-PSI_RGN_MAX_COUNT
    uint16_t wRegionsFlags;      // 62 PSI_RGN_FLG_*
    uint16_t wMinRegionWidth;    // 64 (should be > 0 and < wMaxRegionWidth)
    uint16_t wMaxRegionWidth;    // 66 (should be > 0)
    uint16_t wMinRegionHeight;   // 68 (should be > 0 and < wMaxRegionHeight)
    uint16_t wMaxRegionHeight;   // 70 (should be > 0)
    uint16_t wFanCount;          // 72 if 0 then psiCCDSetFanState always return False
    uint16_t wSynchOutCount;     // 74 count of synchronization outs in device
    uint16_t wSynchModesCount;   // 76 amount of supported synchronization modes
    uint16_t wSynchOut1ModesCount; // 78 amount of supported synch-out modes
    uint16_t wSynchOut2ModesCount; // 80 amount of supported synch-out modes
    uint16_t wCameraRAMSize;     // 82 amount of SDRAM-FPGA-memory in Mbytes
    uint32_t dwImagesToStore;    // 86 count of full images that can be stored in internal memory of controller
    uint32_t dwMinExposure;      // 90 MINimal exposure in NANOSECONDS
    uint32_t dwMaxExposure;      // 94 MAXimal exposure in SECONDS
    uint32_t dwMinPrevDelay;     // 98 MINimal PrevDelay in NANOSECONDS
    uint32_t dwMaxPrevDelay;     //102 MAXimal PrevDelay in SECONDS
    uint32_t dwMinPostDelay;     //106 MINimal PostDelay in NANOSECONDS
    uint32_t dwMaxPostDelay;     //110 MAXimal PostDelay in SECONDS
    uint32_t dwMinBetweenDelay;  //114 MINimal PostDelay in NANOSECONDS
    uint32_t dwMaxBetweenDelay;  //118 MAXimal PostDelay in SECONDS
    uint16_t wSensorType;        //120 sensor type constant
}; // 122

struct TPSICameraParamsV2 {
    int32_t  lRegNum;            //  0 amount of regions used (should be > 0)
    int32_t  lReadoutSpeed;      //  4 readout speed to set
    int32_t  lFactReadoutSpeed;  //  8 readout speed that was really set (read only (in kHz))
    uint16_t wBits;              // 12 amount of data bits per pixel (camera dependend... f.e. PSI_CCD_DATA_*
    uint16_t lSynchMode;         // 14 synchronisation mode - PSICCD_SYNCH_*
    uint16_t wSynchOut1Type;     // 16 out1 synchronization - PSI_CCD_OUT1_*
    uint16_t wSynchOut2Type;     // 18 out2 synchronization - PSI_CCD_OUT2_*
    // delays
    uint16_t wExpUnit;           // 20 one of PSICCD_UNIT_*
    uint16_t wExpValue;          // 22
    uint16_t wPrevUnit;          // 24 one of PSICCD_UNIT_*
    uint16_t wPrevValue;         // 26
    uint16_t wPostUnit;          // 28 one of PSICCD_UNIT_*
    uint16_t wPostValue;         // 30
    uint16_t wBetweenUnit;       // 32 one of PSICCD_UNIT_*
    uint16_t wBetweenValue;      // 34
    // modes
    uint16_t wCCDStandardMode;   // 36 detector operation mode PSI_STANDARD_MODE_*

    // RFU

    uint16_t wCCDAdvancedMode;   // 38 PSI_ADVANCED_MODE_*
    uint16_t wXReadMode;         // 40 HS301_READ_DIRECTION_*
    uint16_t wYReadMode;         // 42 HS301_READ_DIRECTION_*
    uint16_t wPrechargeBus;      // 44 PSI_PARAM_VALUE_*
    uint16_t wXOptions;          // 46 PSI_X_OPTION_*
    // NDR delays
    uint16_t wNDR_Frame0_Unit;   // 48 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame0_Value;  // 50
    uint16_t wNDR_Frame1_Unit;   // 52 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame1_Value;  // 54
    uint16_t wNDR_Frame2_Unit;   // 56 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame2_Value;  // 58
    uint16_t wNDR_Frame3_Unit;   // 60 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame3_Value;  // 62
    uint16_t wNDR_Frame4_Unit;   // 64 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame4_Value;  // 66
    uint16_t wNDR_Frame5_Unit;   // 68 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame5_Value;  // 70
    uint16_t wNDR_Frame6_Unit;   // 72 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame6_Value;  // 74
    uint16_t wNDR_Frame7_Unit;   // 76 one of PSICCD_UNIT_*
    uint16_t wNDR_Frame7_Value;  // 78
    // Double slope reset time
    uint16_t wDSreset_Unit;      // 80 one of PSICCD_UNIT_*
    uint16_t wDSreset_Value;     // 82
    // DAC value
    uint16_t wDAC;               // 84 - allowed values 0-256
    uint16_t wGammaCorrection;   // 86 - 0 or 1

}; // 88

struct TPSICameraStateV2 {
    int32_t  lFPGAStatus;        // 0   current device status - PSICCD_STATUS_*
    int32_t  lErrorCode;         // 4   error codes - PSICCD_ERROR_DEV_*
    int32_t  lCoolingState;      // 8   PSI_CCD_COOLING_*
    int32_t  lSensor1Temp;       // 12  not used if TPSICameraInfo.wCoolingType = PSI_CCD_COOLING_NONE
    int32_t  lSensor2Temp;       // 16  not used if TPSICameraInfo.wCoolingType = PSI_CCD_COOLING_NONE,PSI_CCD_COOLING_VER2
    int32_t  lSensor3Temp;       // 20  not used if TPSICameraInfo.wCoolingType = PSI_CCD_COOLING_NONE,PSI_CCD_COOLING_VER2
    uint16_t wFan1State;         // 24  not used if TPSICameraInfo.wFanCount < 1
    uint16_t wFan2State;         // 26  not used if TPSICameraInfo.wFanCount < 2
    uint16_t wFan3State;         // 28  not used if TPSICameraInfo.wFanCount < 3
    uint16_t wOverheat;          // 30  sensor overheat - fatal hardware error
}; // 30

// Not marked packed in original, but layout is tight (12 bytes)
struct TPSIStepMotor {
    int32_t  lSensor;            // 0
    uint16_t wCurrPosition;      // 4
    uint16_t wCurrSpeed;         // 6
    uint16_t wMaxPosition;       // 8
    uint16_t wLastDirection;     // 10
}; // 12

using TMotorsState = TPSIStepMotor[PSI_MAX_AMOUNT_MOTOR]; // 8*12=96

struct TPSICameraScanParamsV2 {
    int32_t  lFramesToScan;      // 0
    int32_t  lAddrWriteSDRAM;    // 4
    uint16_t wScanMode;          // 8
    uint16_t wSelControlAUX;     // 10
    uint16_t wStateAUX;          // 12
}; // 14

struct TPSIRegisterParams {
    uint16_t wRegister;
    uint16_t wMask;
    uint16_t wValue;
};

struct TPSILampParams {
    uint16_t wCurrState;         // 0
    uint16_t wModeControl;       // 2
    uint16_t wShimWidthPuls;     // 4
    uint16_t wShimPeriodPuls;    // 6
}; // 8

using TPSILampsState = TPSILampParams[PSI_LAMP_MAX_AMOUNT]; // 8

struct TExtMotorsInfo {
    uint16_t wCount;             // 0  количество подключенных шаговых двигателей (0..PSI_CCD_MAX_EXT_MOTORS_COUNT-1)
    uint16_t PositionsCount[PSI_CCD_MAX_EXT_MOTORS_COUNT];
};

struct TExtMotorState {
    uint16_t wError;             // 0
    uint16_t wDestPosition;      // 2
    uint16_t wDestState;         // 4
}; // 6

using TExtMotorsState = TExtMotorState[PSI_CCD_MAX_EXT_MOTORS_COUNT];

struct TPSI_MFC_Info {
    uint16_t wCountValve;        // 0  voltages (riga: max 20/32)
    uint16_t wCountMFC;          // 2  valves   (riga: max 40/48)
    int32_t  lMinVoltage;        // 4
    int32_t  lMaxVoltage;        // 8
}; // 12

struct TPSI_MFC_State {
    uint8_t  StateValve[PSI_BOARD_MFC_VALVE_MAX_COUNT];    // valves (ON\OFF)
    int32_t  StateVoltage[PSI_BOARD_MFC_MAX_COUNT];        // voltages
};

#pragma pack(pop)

#endif // CCD_STRUCTURES_H
