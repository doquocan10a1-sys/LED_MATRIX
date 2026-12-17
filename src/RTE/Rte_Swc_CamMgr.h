#ifndef RTE_SWC_CAMMGR_H
#define RTE_SWC_CAMMGR_H

#include "Rte_Type.h"

FUNC(boolean, RTE_CODE) Rte_Call_Swc_CamMgr_UartRing_PopByte(P2VAR(uint8_t, AUTOMATIC, RTE_CODE) ByteOut);
FUNC(void, RTE_CODE) Rte_Write_Swc_CamMgr_CamData_Data(P2CONST(Rte_CamDataType, AUTOMATIC, RTE_CODE) DataPtr);
FUNC(uint32_t, RTE_CODE) Rte_Call_Swc_CamMgr_Gpt_GetTimeMs(void);

#endif /* RTE_SWC_CAMMGR_H */
