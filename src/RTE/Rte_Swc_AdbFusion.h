#ifndef RTE_SWC_ADBFUSION_H
#define RTE_SWC_ADBFUSION_H

#include "Rte_Type.h"

FUNC(Rte_LightModeType, RTE_CODE) Rte_Read_Swc_AdbFusion_LightMode_Mode(void);
FUNC(void, RTE_CODE) Rte_Read_Swc_AdbFusion_CamData_Data(P2VAR(Rte_CamDataType, AUTOMATIC, RTE_CODE) DataOut);
FUNC(void, RTE_CODE) Rte_Read_Swc_AdbFusion_SweepData_Data(P2VAR(Rte_LidarSweepDataType, AUTOMATIC, RTE_CODE) DataOut);

FUNC(void, RTE_CODE)     Rte_Call_Swc_AdbFusion_IoHwAb_UpdateMatrix(Rte_LightModeType Mode,
                                                                    boolean MatrixActive,
                                                                    uint32_t OffMask,
                                                                    uint32_t RedMask);
FUNC(boolean, RTE_CODE)  Rte_Call_Swc_AdbFusion_IoHwAb_IsLogTxIdle(void);
FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_AdbFusion_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetLidarOvf(void);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetCamOvf(void);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_Gpt_GetTimeMs(void);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetLidarErr(void);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_AdbFusion_UartRing_GetCamErr(void);

#endif /* RTE_SWC_ADBFUSION_H */
