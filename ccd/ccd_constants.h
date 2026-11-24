#ifndef CCD_CONSTANTS_H
#define CCD_CONSTANTS_H

// Converted from PSI_CCD_Common2_u.pas
// Proscan Special Instruments device types
constexpr int PSI_DEVICE_UNKNOWN   = -1;
constexpr int PSI_DEVICE_HS_101H   = 1;
constexpr int PSI_DEVICE_HS_191HD  = 2;
constexpr int PSI_DEVICE_HR_110_6  = 3;
constexpr int PSI_DEVICE_HS_101_3  = 4;
constexpr int PSI_DEVICE_HS_190IR  = 5;
constexpr int PSI_DEVICE_MSAC      = 6;
constexpr int PSI_DEVICE_HS_201F   = 7;
constexpr int PSI_DEVICE_HS_301F   = 8;
constexpr int PSI_DEVICE_HLS_192HD = 9;
constexpr int PSI_DEVICE_MC121     = 10;
constexpr int PSI_DEVICE_MC122     = 11;
constexpr int PSI_DEVICE_MC123     = 12;
constexpr int PSI_DEVICE_MC124     = 13;
constexpr int PSI_DEVICE_HS_102H   = 14;
constexpr int PSI_DEVICE_HS_102H_FPGA = 15;
constexpr int PSI_DEVICE_HS_101H_FPGA = 16;
constexpr int PSI_DEVICE_RC210_E      = 17;
constexpr int PSI_DEVICE_RC210_R      = 18;
constexpr int PSI_DEVICE_RC210_T      = 19;

constexpr int PSI_MAX_DEVICE_TYPE     = 19;

// SENSOR TYPES
constexpr int PSI_SENSOR_UNKNOWN     = 0;
constexpr int PSI_SENSOR_S9840       = 1;

constexpr int PSI_SENSOR_S7017_1007  = 10;
constexpr int PSI_SENSOR_S7017_1008  = 11;

constexpr int PSI_SENSOR_S7030_0908  = 20;
constexpr int PSI_SENSOR_S7030_1006  = 21;
constexpr int PSI_SENSOR_S7030_1008  = 22;

constexpr int PSI_SENSOR_S7031_1006  = 30;
constexpr int PSI_SENSOR_S7031_1007  = 31;
constexpr int PSI_SENSOR_S7031_1008  = 32;

constexpr int PSI_SENSOR_S7170_0909  = 40;
constexpr int PSI_SENSOR_S7171_0909  = 41;
constexpr int PSI_SENSOR_S7172_0909  = 42;

constexpr int PSI_SENSOR_S8378_1024Q = 50;
constexpr int PSI_SENSOR_S8667_1010  = 51;

constexpr int PSI_SENSOR_S9737_01    = 60;

constexpr int PSI_SENSOR_S9970_1007  = 70;

constexpr int PSI_SENSOR_S10141_1109 = 80;

constexpr int PSI_SENSOR_S10142_1107 = 90;
constexpr int PSI_SENSOR_S10142_1108 = 91;
constexpr int PSI_SENSOR_S10142_1109 = 92;

constexpr int PSI_SENSOR_G9201_256S  = 100;
constexpr int PSI_SENSOR_G9202_512S  = 101;
constexpr int PSI_SENSOR_G9203_256S  = 102;
constexpr int PSI_SENSOR_G9204_512S  = 103;
constexpr int PSI_SENSOR_G9208_256W  = 104;

constexpr int PSI_SENSOR_I5_A1300_M2 = 110;
constexpr int PSI_SENSOR_I5_A1300_C2 = 111;

constexpr int PSI_SENSOR_LUPA_4000M  = 200;

// PROSCAN LINUX OS VERSIONS
constexpr int PSI_LINUX_2XXX                  = 10; // 2.X.XX

// MAX counts
constexpr int PSI_CCD_MAX_SYNCH_OUTS_COUNT  = 4;
constexpr int PSI_CCD_MAX_THERMOELEMENTS    = 4;
constexpr int PSI_CCD_MAX_FANS_COUNT        = 4;
constexpr int PSI_CCD_MAX_SPEEDS_COUNT      = 8;
constexpr int PSI_CCD_MAX_DATABITS_COUNT    = 8;
constexpr int PSI_CCD_MAX_MOTORS_COUNT      = 16;
constexpr int PSI_CCD_MAX_EXT_MOTORS_COUNT  = 64;
constexpr int PSI_BOARD_MFC_VALVE_MAX_COUNT = 20;
constexpr int PSI_BOARD_MFC_MAX_COUNT       = 20;

// device status
constexpr int PSI_CCD_STATUS_FATAL_ERROR      = -1;
constexpr int PSI_CCD_STATUS_IDLE             = 0;
constexpr int PSI_CCD_STATUS_DATA_READY       = 1;
constexpr int PSI_CCD_STATUS_MEASURING        = 2;
constexpr int PSI_CCD_STATUS_WAIT_SYNCH       = 3;
constexpr int PSI_CCD_STATUS_COOLING          = 4; // cooling to needed value in progress
constexpr int PSI_CCD_STATUS_DATA_PROCESSING  = 5;

// Mode Synchronization CCD
constexpr int PSI_CCD_SYNCH_SOFT                    = 0;
constexpr int PSI_CCD_SYNCH_HARDWARE                = 1;
constexpr int PSI_CCD_SYNCH_EXT_RISING_EDGE_TYPE1   = 2;
constexpr int PSI_CCD_SYNCH_EXT_RISING_EDGE_TYPE2   = 3;
constexpr int PSI_CCD_SYNCH_EXT_FALLING_EDGE_TYPE1  = 10;
constexpr int PSI_CCD_SYNCH_EXT_FALLING_EDGE_TYPE2  = 11;

// synchronization consts (OUT1)
// SYNCH OUT1
constexpr int PSI_CCD_OUT1_SYNCH_EXP_NEGATIVE        = 0; // exposure (pulse polar negative)
constexpr int PSI_CCD_OUT1_SYNCH_EXP_POSITIVE        = 1; // exposure (pulse polar positive)
constexpr int PSI_CCD_OUT1_SYNCH_PRED_DELAY_NEGATIVE = 2; // delay before exposure (pulse polar negative)
constexpr int PSI_CCD_OUT1_SYNCH_POST_DELAY_NEGATIVE = 3; // delay after exposure  (pulse polar negative)
constexpr int PSI_CCD_OUT1_SYNCH_EXT_SYNCH_0         = 4; // synch in 0
constexpr int PSI_CCD_OUT1_SYNCH_EXT_SYNCH_1         = 5; // synch in 1, if not connected - logical 1
constexpr int PSI_CCD_OUT1_SYNCH_REGISTER_BIT0       = 6; // user register bit0, or logical 0 if not used
constexpr int PSI_CCD_OUT1_SYNCH_SOFT_START_SCAN     = 7; // software start scan
constexpr int PSI_CCD_OUT1_SYNCH_RESERVED            = 8; // software start scan

// SYNCH OUT2
constexpr int PSI_CCD_OUT2_SYNCH_EXP_NEGATIVE        = 0; // exposure (pulse polar negative)
constexpr int PSI_CCD_OUT2_SYNCH_EXP_POSITIVE        = 1; // exposure (pulse polar positive)
constexpr int PSI_CCD_OUT2_SYNCH_PRED_DELAY_NEGATIVE = 2; // delay before exposure (pulse polar negative)
constexpr int PSI_CCD_OUT2_SYNCH_POST_DELAY_NEGATIVE = 3; // delay after exposure  (pulse polar negative)
constexpr int PSI_CCD_OUT2_SYNCH_EXT_SYNCH_0         = 4; // synch in 0
constexpr int PSI_CCD_OUT2_SYNCH_EXT_SYNCH_1         = 5; // synch in 1, if not connected - logical 1
constexpr int PSI_CCD_OUT2_SYNCH_REGISTER_BIT1       = 6; // user register bit0, or logical 0 if not used
constexpr int PSI_CCD_OUT2_SYNCH_SOFT_START_SCAN     = 7; // software start scan
constexpr int PSI_CCD_OUT2_SYNCH_RESERVED            = 8; // software start scan

// Standard mode CCD
constexpr int PSI_STANDARD_MODE_CCD_PARALLEL         = 0; // parallel
constexpr int PSI_STANDARD_MODE_CCD_SERIAL           = 1; // serial
constexpr int PSI_STANDARD_MODE_CCD_LOW_DARK         = 2; // low dark current (for Hamamatsu)
constexpr int PSI_STANDARD_MODE_CCD_LARGE_FULL_WELL  = 3; // lage full well (for Hamamatsu)

// Advanced mode CCD
constexpr int PSI_ADVANCED_MODE_CCD_NONE             = 0; // turn off
constexpr int PSI_ADVANCED_MODE_CCD_NDR              = 1; // non destructives
constexpr int PSI_ADVANCED_MODE_CCD_DOUBLE_SLOPE     = 2; // double slope

// Nbit data CCD
constexpr int PSI_CCD_DATA_8BIT   = 0;
constexpr int PSI_CCD_DATA_10BIT  = 1;
constexpr int PSI_CCD_DATA_12BIT  = 2;
constexpr int PSI_CCD_DATA_14BIT  = 3;
constexpr int PSI_CCD_DATA_16BIT  = 4;

// functions return values consts
constexpr int PSI_ACK_ERROR_FATAL             = -2;
constexpr int PSI_ACK_ERROR                   = -1;
constexpr int PSI_ACK_NO_ERROR                = 0;

// units of delays
constexpr int PSI_CCD_UNIT_NSEK               = 0;
constexpr int PSI_CCD_UNIT_MKS                = 1;
constexpr int PSI_CCD_UNIT_MSEK               = 2;
constexpr int PSI_CCD_UNIT_SEK                = 3;
constexpr int PSI_CCD_UNIT_MIN                = 4;
constexpr int PSI_CCD_UNIT_HOURS              = 5;

// Cooler states
constexpr int PSI_CCD_FAN_OFF                 = 0;
constexpr int PSI_CCD_FAN_ON                  = 1;

// Cooling types
constexpr int PSI_CCD_COOLING_TYPE_NONE       = 0; // there is NO any thermo-sensors
constexpr int PSI_CCD_COOLING_TYPE_VER1       = 1; // 3 thermo-sensors: built-in to ccd-sensor, near of it and inside camera
constexpr int PSI_CCD_COOLING_TYPE_VER2       = 2; // 1 thermo-sensor : built-in to ccd-sensor

// cooling state
constexpr int PSI_CCD_COOLING_OFF             = 0;
constexpr int PSI_CCD_COOLING_IN_PROCESS      = 1;
constexpr int PSI_CCD_COOLING_TEMP_IS_SET     = 2;

// acquisition modes
constexpr int PSI_CCD_AMODE_UNDEFINED         = 65535; // unknown
constexpr int PSI_CCD_AMODE_LIMITED           = 0;     // limited scan of N images
constexpr int PSI_CCD_AMODE_NON_STOP          = 1;     // non stop scan of N images

constexpr int PSI_RGN_FLG_NOTHING             =  0; // HS 101H
constexpr int PSI_RGN_FLG_EVEN_START          =  1; // HS 301 - (left,top) of region must be even numbers
constexpr int PSI_RGN_FLG_DIV_BY_4            =  2;
constexpr int PSI_RGN_FLG_DIV_BY_8            =  4; // HS 101/102 FPGA
constexpr int PSI_RGN_FLG_DIV_BY_16           =  8;
constexpr int PSI_RGN_FLG_ONLY_FVB            = 16; // HLS 190

constexpr int PSI_RGN_MAX_COUNT               = 8;

// common parameter state
constexpr int PSI_PARAM_VALUE_NO              = 0;
constexpr int PSI_PARAM_VALUE_YES             = 1;

// X axis registration options
constexpr int PSI_X_OPTION_NONE               = 0;
constexpr int PSI_X_OPTION_AVERAGING          = 1;
constexpr int PSI_X_OPTION_SUBSAMPLING        = 2;
constexpr int PSI_Y_OPTION_SUBSAMPLING        = 4;
constexpr int PSI_Y_OPTION_AVERAGING          = 8;

// read direction for axis X or Y
constexpr int PSI_READ_DIRECTION_FORWARD      = 0;
constexpr int PSI_READ_DIRECTION_BACKWARD     = 1;

constexpr int PSI_DEV_LOG_SIZE                = 1024*1024; // 1 Mb

// new motors constants
constexpr int PSI_MAX_AMOUNT_MOTOR            = 8;
constexpr int PSI_LAMP_MAX_AMOUNT             = 1;

constexpr int PSI_MOTOR_SENSOR_MIN            = 0;
constexpr int PSI_MOTOR_SENSOR_MAX            = 1;
constexpr int PSI_MOTOR_SENSOR_NOT_VALID      = -1;

constexpr int PSI_MOTOR_MOVE_FORWARD          = 0;
constexpr int PSI_MOTOR_MOVE_BACKWARD         = 1;

// for NDR calculations
constexpr int MAX_NDR_IMG_COUNT               = 8;
constexpr int NDR_MSEK_ADD_DELAY              = 10; // additional delay to min allowed exp in NDR calculations

constexpr int OVERHEAT_NO                     = 0;
constexpr int OVERHEAT_YES                    = 1;

constexpr int PSI_ADC_OFFSET_REGISTER         = 1;
constexpr int PSI_ADC_GAIN_REGISTER           = 4;

// lamp
constexpr int PSI_LAMP_OFF                    = 0;
constexpr int PSI_LAMP_ON                     = 1;
constexpr int PSI_LAMP_CONTROL_SOFT           = 0;
constexpr int PSI_LAMP_CONTROL_HARD           = 1;

constexpr int AUX_SEL_CONTROL_SOFT            = 0;
constexpr int AUX_SEL_CONTROL_HARD            = 1;
constexpr int AUX_CONTROL_AUX_ENABLE          = 1;
constexpr int AUX_CONTROL_AUX_DISABLE         = 0;

constexpr int PSI_BOARD_MFC_VALVE_OPEN        = 1;
constexpr int PSI_BOARD_MFC_VALVE_CLOSE       = 2;

// error codes
constexpr int PSI_EXT_STEP_MOTOR_NO_ERROR     = 0;
constexpr int PSI_EXT_STEP_MOTOR_ERROR        = 1;

// wDestinationState in TExtMotorsState
constexpr int PSI_EXT_STEP_MOTOR_ON_POSITION          = 0;
constexpr int PSI_EXT_STEP_MOTOR_MOVING_TO_POSITION   = 1;

#endif // CCD_CONSTANTS_H
