#ifndef RTE_SWC_LIDARMGR_H
#define RTE_SWC_LIDARMGR_H

#include "Rte_Type.h"

FUNC(uint16_t, RTE_CODE) Rte_Call_Swc_LidarMgr_UartRing_GetCount(void);
FUNC(uint8_t, RTE_CODE)  Rte_Call_Swc_LidarMgr_UartRing_Peek(uint16_t Offset);
FUNC(void, RTE_CODE)     Rte_Call_Swc_LidarMgr_UartRing_Consume(uint16_t Count);
FUNC(boolean, RTE_CODE)  Rte_Call_Swc_LidarMgr_IoHwAb_IsLogTxIdle(void);
FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_LidarMgr_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len);

FUNC(void, RTE_CODE) Rte_Write_Swc_LidarMgr_SweepData_Data(P2CONST(Rte_LidarSweepDataType, AUTOMATIC, RTE_CODE) DataPtr);
FUNC(void, RTE_CODE) Rte_Trigger_Swc_LidarMgr_OnSweepCompleted(void);

#endif /* RTE_SWC_LIDARMGR_H */
