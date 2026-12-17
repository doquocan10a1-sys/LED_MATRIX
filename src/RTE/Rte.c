#include "Rte.h"
#include "Rte_Swc_ModeCtrl.h"
#include "Rte_Swc_CamMgr.h"
#include "Rte_Swc_LidarMgr.h"
#include "Rte_Swc_AdbFusion.h"

#include "IoHwAb.h"
#include "Cdd_UartRing.h"
#include "Uart_Wrapper.h"
#include "Gpt_Wrapper.h"

#include "Swc_AdbFusion.h"
#include <string.h>

/* =========================================================================
 * VFB INTERNAL BUFFERS
 * ========================================================================= */
static Rte_LightModeType      Rte_Buffer_LightMode;
static Rte_CamDataType        Rte_Buffer_CamData;
static Rte_LidarSweepDataType Rte_Buffer_LidarSweepData;

/* =========================================================================
 * LIFECYCLE
 * ========================================================================= */
FUNC(void, RTE_CODE) Rte_Init(void)
{
    Rte_Buffer_LightMode = IOHWAB_MODE_PHA;
    (void)memset(&Rte_Buffer_CamData, 0, sizeof(Rte_Buffer_CamData));
    (void)memset(&Rte_Buffer_LidarSweepData, 0, sizeof(Rte_Buffer_LidarSweepData));
}

/* =========================================================================
 * 1. Swc_ModeCtrl PORTS
 * ========================================================================= */
FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_GetModeBtnEvent(void)
{
    return IoHwAb_GetModeButtonPressedEvent();
}

FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_GetFogBtnEvent(void)
{
    return IoHwAb_GetFogButtonPressedEvent();
}

FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_IsLogTxIdle(void)
{
    return IoHwAb_IsDebugLogTxIdle();
}

FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len)
{
    return IoHwAb_SendDebugLog(StrPtr, Len);
}

FUNC(void, RTE_CODE) Rte_Write_Swc_ModeCtrl_LightMode_Mode(Rte_LightModeType Mode)
{
    Rte_Buffer_LightMode = Mode;
}

FUNC(void, RTE_CODE) Rte_Trigger_Swc_ModeCtrl_OnModeChanged(void)
{
    Swc_AdbFusion_OnModeChangedRunnable();
}

/* =========================================================================
 * 2. Swc_CamMgr PORTS
 * ========================================================================= */
FUNC(boolean, RTE_CODE) Rte_Call_Swc_CamMgr_UartRing_PopByte(P2VAR(uint8_t, AUTOMATIC, RTE_CODE) ByteOut)
{
    return Cdd_UartRing_PopByte(UART_CHANNEL_CAM, ByteOut);
}

FUNC(void, RTE_CODE) Rte_Write_Swc_CamMgr_CamData_Data(P2CONST(Rte_CamDataType, AUTOMATIC, RTE_CODE) DataPtr)
{
    if (DataPtr != NULL_PTR)
    {
        Rte_Buffer_CamData = *DataPtr;
    }
}

/* =========================================================================
 * 3. Swc_LidarMgr PORTS
 * ========================================================================= */
FUNC(uint16_t, RTE_CODE) Rte_Call_Swc_LidarMgr_UartRing_GetCount(void)
{
    return Cdd_UartRing_GetCount(UART_CHANNEL_LIDAR);
}

FUNC(uint8_t, RTE_CODE) Rte_Call_Swc_LidarMgr_UartRing_Peek(uint16_t Offset)
{
    return Cdd_UartRing_Peek(UART_CHANNEL_LIDAR, Offset);
}

FUNC(void, RTE_CODE) Rte_Call_Swc_LidarMgr_UartRing_Consume(uint16_t Count)
{
    Cdd_UartRing_Consume(UART_CHANNEL_LIDAR, Count);
}

FUNC(boolean, RTE_CODE) Rte_Call_Swc_LidarMgr_IoHwAb_IsLogTxIdle(void)
{
    return IoHwAb_IsDebugLogTxIdle();
}

FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_LidarMgr_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len)
{
    return IoHwAb_SendDebugLog(StrPtr, Len);
}

FUNC(void, RTE_CODE) Rte_Write_Swc_LidarMgr_SweepData_Data(P2CONST(Rte_LidarSweepDataType, AUTOMATIC, RTE_CODE) DataPtr)
{
    if (DataPtr != NULL_PTR)
    {
        Rte_Buffer_LidarSweepData = *DataPtr;
    }
}

FUNC(void, RTE_CODE) Rte_Trigger_Swc_LidarMgr_OnSweepCompleted(void)
{
    Swc_AdbFusion_OnSweepCompletedRunnable();
}

/* =========================================================================
 * 4. Swc_AdbFusion PORTS
 * ========================================================================= */
FUNC(Rte_LightModeType, RTE_CODE) Rte_Read_Swc_AdbFusion_LightMode_Mode(void)
{
    return Rte_Buffer_LightMode;
}

FUNC(void, RTE_CODE) Rte_Read_Swc_AdbFusion_CamData_Data(P2VAR(Rte_CamDataType, AUTOMATIC, RTE_CODE) DataOut)
{
    if (DataOut != NULL_PTR)
    {
        *DataOut = Rte_Buffer_CamData;
    }
}

FUNC(void, RTE_CODE) Rte_Read_Swc_AdbFusion_SweepData_Data(P2VAR(Rte_LidarSweepDataType, AUTOMATIC, RTE_CODE) DataOut)
{
    if (DataOut != NULL_PTR)
    {
        *DataOut = Rte_Buffer_LidarSweepData;
    }
}

FUNC(void, RTE_CODE) Rte_Call_Swc_AdbFusion_IoHwAb_UpdateMatrix(Rte_LightModeType Mode,
                                                               boolean MatrixActive,
                                                               uint32_t OffMask,
                                                               uint32_t RedMask)
{
    IoHwAb_UpdateHeadlightMatrix(Mode, MatrixActive, OffMask, RedMask);
}

FUNC(boolean, RTE_CODE) Rte_Call_Swc_AdbFusion_IoHwAb_IsLogTxIdle(void)
{
    return IoHwAb_IsDebugLogTxIdle();
}

FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_AdbFusion_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len)
{
    return IoHwAb_SendDebugLog(StrPtr, Len);
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetLidarOvf(void)
{
    return Cdd_UartRing_GetOverflowCount(UART_CHANNEL_LIDAR);
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetCamOvf(void)
{
    return Cdd_UartRing_GetOverflowCount(UART_CHANNEL_CAM);
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetLidarErr(void)
{
    return Cdd_UartRing_GetErrorCount(UART_CHANNEL_LIDAR);
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetCamErr(void)
{
    return Cdd_UartRing_GetErrorCount(UART_CHANNEL_CAM);
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_CamMgr_Gpt_GetTimeMs(void)
{
    return Gpt_GetTimeMs();
}

FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs(void)
{
    return Gpt_GetTimeMs();
}
