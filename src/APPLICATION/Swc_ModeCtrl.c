#include "Swc_ModeCtrl.h"
#include "Rte_Swc_ModeCtrl.h"
#include <stdio.h>

static Rte_LightModeType g_mode;
static char              g_mode_log[64];

static void Swc_ModeCtrl_SetMode(Rte_LightModeType newMode)
{
    if (newMode == g_mode)
    {
        return;
    }

    g_mode = newMode;
    Rte_Write_Swc_ModeCtrl_LightMode_Mode(g_mode);

    /* Log TRUOC khi bit-bang LED (bit-bang tat ngat ~8 ms) */
    if (Rte_Call_Swc_ModeCtrl_IoHwAb_IsLogTxIdle() == TRUE)
    {
        const char *desc =
            (newMode == IOHWAB_MODE_PHA) ? "PHA: fusion 24 den + 2 den phu trang" :
            (newMode == IOHWAB_MODE_COT) ? "COT TRANG: 2 den phu trang full" :
                                           "FOG: 24 den tat, 2 den phu mau cam";

        int n = snprintf(g_mode_log, sizeof(g_mode_log), "[MODE] %s\r\n", desc);
        if (n > 0)
        {
            uint16_t len = (uint16_t)((n < (int)sizeof(g_mode_log)) ? n : ((int)sizeof(g_mode_log) - 1));
            (void)Rte_Call_Swc_ModeCtrl_IoHwAb_SendLog(g_mode_log, len);
        }
    }

    Rte_Trigger_Swc_ModeCtrl_OnModeChanged();
}

void Swc_ModeCtrl_Init(void)
{
    g_mode = IOHWAB_MODE_PHA;
    Rte_Write_Swc_ModeCtrl_LightMode_Mode(g_mode);
}

void Swc_ModeCtrl_Runnable(void)
{
    boolean p_mode = Rte_Call_Swc_ModeCtrl_IoHwAb_GetModeBtnEvent();
    boolean p_fog  = Rte_Call_Swc_ModeCtrl_IoHwAb_GetFogBtnEvent();

    if (p_mode == TRUE)
    {
        if (g_mode == IOHWAB_MODE_PHA)
        {
            Swc_ModeCtrl_SetMode(IOHWAB_MODE_COT);
        }
        else if (g_mode == IOHWAB_MODE_COT)
        {
            Swc_ModeCtrl_SetMode(IOHWAB_MODE_PHA);
        }
        else
        {
            /* Thoat SUONG MU -> tu vao COT TRANG */
            Swc_ModeCtrl_SetMode(IOHWAB_MODE_COT);
        }
    }
    else if (p_fog == TRUE)
    {
        if (g_mode != IOHWAB_MODE_FOG)
        {
            Swc_ModeCtrl_SetMode(IOHWAB_MODE_FOG);
        }
    }
}
