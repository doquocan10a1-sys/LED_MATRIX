#include "Cdd_Ws2812.h"
#include "Dio_Wrapper.h"
#include "Gpt_Wrapper.h"
#include "sdk_project_config.h"
#include <string.h>

/* =========================================================================
 * PRIVATE HARDWARE DEFINITIONS & FRAME BUFFER
 * ========================================================================= */
#define WS2812_PORT             PTD
#define WS2812_PIN              8U

/* Bộ đệm màu theo thứ tự truyền của WS2812: [0]=G, [1]=R, [2]=B */
static uint8_t Cdd_Ws2812_GrbBuf[CDD_WS2812_NUM_LEDS][3];

/* =========================================================================
 * BIT-BANGING ASSEMBLY MACROS (Timing 48MHz/80MHz từ bản bare-metal)
 * ========================================================================= */
#define WS2812_SEND_BIT_1() \
    do { \
        WS2812_PORT->PSOR = (1UL << WS2812_PIN); \
        __asm volatile ( \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n" \
        ); \
        WS2812_PORT->PCOR = (1UL << WS2812_PIN); \
        __asm volatile ( \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n" \
        ); \
    } while (0)

#define WS2812_SEND_BIT_0() \
    do { \
        WS2812_PORT->PSOR = (1UL << WS2812_PIN); \
        __asm volatile ( \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n" \
        ); \
        WS2812_PORT->PCOR = (1UL << WS2812_PIN); \
        __asm volatile ( \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n nop \n nop \n nop \n" \
            "nop \n nop \n nop \n nop \n nop \n" \
        ); \
    } while (0)

static inline void Cdd_Ws2812_SendByte(uint8_t ByteVal)
{
    int8_t bit;
    for (bit = 7; bit >= 0; bit--)
    {
        if (((ByteVal >> (uint8_t)bit) & 0x01U) != 0U)
        {
            WS2812_SEND_BIT_1();
        }
        else
        {
            WS2812_SEND_BIT_0();
        }
    }
}

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_Init(void)
{
    Cdd_Ws2812_ClearAll();
    Dio_WriteChannel(DIO_CHANNEL_WS2812_DIN, STD_LOW);
}

FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_ClearAll(void)
{
    (void)memset(Cdd_Ws2812_GrbBuf, 0, sizeof(Cdd_Ws2812_GrbBuf));
}

FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_SetPixelRgb(uint16_t Index, uint8_t R, uint8_t G, uint8_t B)
{
    if (Index < CDD_WS2812_NUM_LEDS)
    {
        Cdd_Ws2812_GrbBuf[Index][0] = G;
        Cdd_Ws2812_GrbBuf[Index][1] = R;
        Cdd_Ws2812_GrbBuf[Index][2] = B;
    }
}

FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_Flush(void)
{
    uint16_t i;

    /* Kéo chân Data xuống mức thấp và chờ > 50us để chốt khung Reset WS2812 */
    WS2812_PORT->PCOR = (1UL << WS2812_PIN);
    Gpt_DelayCycles(2400U);

    /* Tắt ngắt toàn cục trong ~8ms để đảm bảo độ rộng xung nano-giây */
    INT_SYS_DisableIRQGlobal();
    for (i = 0U; i < CDD_WS2812_NUM_LEDS; i++)
    {
        Cdd_Ws2812_SendByte(Cdd_Ws2812_GrbBuf[i][0]); /* G */
        Cdd_Ws2812_SendByte(Cdd_Ws2812_GrbBuf[i][1]); /* R */
        Cdd_Ws2812_SendByte(Cdd_Ws2812_GrbBuf[i][2]); /* B */
    }
    WS2812_PORT->PCOR = (1UL << WS2812_PIN);
    INT_SYS_EnableIRQGlobal();
}
