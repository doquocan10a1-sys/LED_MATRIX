#include "Mcu_Wrapper.h"
#include "sdk_project_config.h"
/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, MCU_CODE) Mcu_Init(void)
{
    /* Nạp bảng cấu hình Clock Tree sinh ra từ công cụ Clocks (.mex) */
    (void)CLOCK_SYS_Init(g_clockManConfigsArr,
                         CLOCK_MANAGER_CONFIG_CNT,
                         g_clockManCallbacksArr,
                         CLOCK_MANAGER_CALLBACK_CNT);

    /* Áp dụng cấu hình xung nhịp số 0 ngay lập tức */
    (void)CLOCK_SYS_UpdateConfiguration(0U, CLOCK_MANAGER_POLICY_FORCIBLE);

}

FUNC(uint32_t, MCU_CODE) Mcu_GetCoreClockHz(void)
{
    uint32_t freqHz = 0U;

    if (CLOCK_SYS_GetFreq(CORE_CLK, &freqHz) != STATUS_SUCCESS)
    {
        freqHz = MCU_DEFAULT_CORE_CLK_HZ;
    }

    return freqHz;
}

FUNC(uint32_t, MCU_CODE) Mcu_GetBusClockHz(void)
{
    uint32_t freqHz = 0U;

    if (CLOCK_SYS_GetFreq(BUS_CLK, &freqHz) != STATUS_SUCCESS)
    {
        freqHz = MCU_DEFAULT_CORE_CLK_HZ / 2U;
    }

    return freqHz;
}
