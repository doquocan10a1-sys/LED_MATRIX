#ifndef RTE_SWC_MODECTRL_H
#define RTE_SWC_MODECTRL_H

#include "Rte_Type.h"

FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_GetModeBtnEvent(void);
FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_GetFogBtnEvent(void);
FUNC(boolean, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_IsLogTxIdle(void);
FUNC(Std_ReturnType, RTE_CODE) Rte_Call_Swc_ModeCtrl_IoHwAb_SendLog(P2CONST(char, AUTOMATIC, RTE_CODE) StrPtr, uint16_t Len);

FUNC(void, RTE_CODE) Rte_Write_Swc_ModeCtrl_LightMode_Mode(Rte_LightModeType Mode);
FUNC(void, RTE_CODE) Rte_Trigger_Swc_ModeCtrl_OnModeChanged(void);

#endif /* RTE_SWC_MODECTRL_H */
