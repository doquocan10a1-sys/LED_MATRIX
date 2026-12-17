#include "Dio_Wrapper.h"
#include "sdk_project_config.h"

/* Bảng ánh xạ từ ID kênh AUTOSAR sang Port và Pin phần cứng của S32K144 */
typedef struct
{
    GPIO_Type * base;
    uint32_t    pin;
} Dio_ChannelMapType;

static const Dio_ChannelMapType Dio_ChannelMap[DIO_CHANNEL_MAX] =
{
    [DIO_CHANNEL_BTN_SW2]    = { PTC, 12U },
    [DIO_CHANNEL_BTN_SW3]    = { PTC, 13U },
    [DIO_CHANNEL_WS2812_DIN] = { PTD,  8U }
};

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(Dio_LevelType, DIO_CODE) Dio_ReadChannel(Dio_ChannelType ChannelId)
{
    Dio_LevelType level = STD_LOW;

    if (ChannelId < DIO_CHANNEL_MAX)
    {
        uint32_t portVal = PINS_DRV_ReadPins(Dio_ChannelMap[ChannelId].base);
        if ((portVal & (1UL << Dio_ChannelMap[ChannelId].pin)) != 0UL)
        {
            level = STD_HIGH;
        }
    }

    return level;
}

FUNC(void, DIO_CODE) Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level)
{
    if (ChannelId < DIO_CHANNEL_MAX)
    {
        uint8_t sdkLevel = (Level == STD_HIGH) ? 1U : 0U;
        PINS_DRV_WritePin(Dio_ChannelMap[ChannelId].base,
                          Dio_ChannelMap[ChannelId].pin,
                          sdkLevel);
    }
}

FUNC(void, DIO_CODE) Dio_FlipChannel(Dio_ChannelType ChannelId)
{
    if (ChannelId < DIO_CHANNEL_MAX)
    {
        PINS_DRV_TogglePins(Dio_ChannelMap[ChannelId].base,
                            (1UL << Dio_ChannelMap[ChannelId].pin));
    }
}
