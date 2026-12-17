#ifndef APP_CFG_H
#define APP_CFG_H

#include "Std_Types.h"

/* Thong so hieu chinh dung chung: sua o day, log khoi dong tu cap nhat theo */

/* Camera */
#define APP_CAM_ANGLE_OFFSET_DEG    0.0f
#define APP_CAM_ANGLE_SIGN          1.0f
#define APP_CAM_HFOV_DEG            60.0f
#define APP_CAM_AXIS_LIDAR_DEG      180.0f

/* Nut nhan */
#define APP_BTN_MODE_ACTIVE_LEVEL   STD_HIGH
#define APP_BTN_FOG_ACTIVE_LEVEL    STD_HIGH

/* 2 bong phu */
#define APP_AUX_LED_A_IDX           103
#define APP_AUX_LED_B_IDX           168
#define APP_AUX_PHA_PCT             60
#define APP_AUX_COT_PCT             100

/* Mau suong mu */
#define APP_FOG_COLOR_R             255
#define APP_FOG_COLOR_G             168
#define APP_FOG_COLOR_B             0

#endif /* APP_CFG_H */
