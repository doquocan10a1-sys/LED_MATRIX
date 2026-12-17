#include "Gpt_Wrapper.h"
#include "Mcu_Wrapper.h"

/* =========================================================================
 * ARM CORTEX-M4 DWT REGISTERS (Giữ nguyên từ bản bare-metal)
 * ========================================================================= */
#define GPT_ARM_DEMCR           (*(volatile uint32_t *)0xE000EDFCUL)
#define GPT_ARM_DEMCR_TRCENA    (1UL << 24)
#define GPT_ARM_DWT_CTRL        (*(volatile uint32_t *)0xE0001000UL)
#define GPT_ARM_DWT_CYCCNT      (*(volatile uint32_t *)0xE0001004UL)
#define GPT_ARM_DWT_CYCCNTEN    (1UL << 0)

/* =========================================================================
 * PRIVATE VARIABLES
 * ========================================================================= */
static uint32_t Gpt_CyclesPerMs = 80000U;   /* Mặc định 80 MHz nếu chưa đọc được clock */

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, GPT_CODE) Gpt_Init(void)
{
    uint32_t coreHz = Mcu_GetCoreClockHz();

    if (coreHz >= 1000U)
    {
        Gpt_CyclesPerMs = coreHz / 1000U;
    }

    GPT_ARM_DEMCR     |= GPT_ARM_DEMCR_TRCENA;
    GPT_ARM_DWT_CYCCNT = 0U;
    GPT_ARM_DWT_CTRL  |= GPT_ARM_DWT_CYCCNTEN;
}

FUNC(uint32_t, GPT_CODE) Gpt_GetTimeMs(void)
{
    static uint32_t lastCyc = 0U;
    static uint32_t remCyc  = 0U;
    static uint32_t totalMs = 0U;

    uint32_t nowCyc = GPT_ARM_DWT_CYCCNT;
    remCyc  += (nowCyc - lastCyc);
    lastCyc  = nowCyc;

    totalMs += (remCyc / Gpt_CyclesPerMs);
    remCyc   = (remCyc % Gpt_CyclesPerMs);

    return totalMs;
}

FUNC(void, GPT_CODE) Gpt_DelayCycles(volatile uint32_t Cycles)
{
    __asm volatile (
        "1: subs %0, %0, #1 \n"
        "   bne 1b          \n"
        : "+r" (Cycles)
        :
        : "cc"
    );
}
