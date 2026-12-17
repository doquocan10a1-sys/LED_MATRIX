#ifndef DIO_WRAPPER_H
#define DIO_WRAPPER_H

#include "Std_Types.h"

/* =========================================================================
 * DIO CHANNEL DEFINITIONS (ID kênh phần cứng)
 * ========================================================================= */
typedef uint8_t Dio_ChannelType;
typedef uint8_t Dio_LevelType;

#define DIO_CHANNEL_BTN_SW2     ((Dio_ChannelType)0U)   /* PTC12 - Nút nhấn 1 */
#define DIO_CHANNEL_BTN_SW3     ((Dio_ChannelType)1U)   /* PTC13 - Nút nhấn 2 */
#define DIO_CHANNEL_WS2812_DIN  ((Dio_ChannelType)2U)   /* PTD8  - Data LED Matrix */
#define DIO_CHANNEL_MAX         ((Dio_ChannelType)3U)

/* =========================================================================
 * PUBLIC API PROTOTYPES (MCAL - DIO)
 * ========================================================================= */

/**
 * @brief  Đọc mức logic hiện tại của một kênh DIO (STD_HIGH hoặc STD_LOW).
 * @param  ChannelId: ID kênh định nghĩa ở trên (DIO_CHANNEL_*).
 * @return STD_HIGH (1) hoặc STD_LOW (0).
 */
FUNC(Dio_LevelType, DIO_CODE) Dio_ReadChannel(Dio_ChannelType ChannelId);

/**
 * @brief  Ghi mức logic (STD_HIGH hoặc STD_LOW) ra một kênh DIO Output.
 * @param  ChannelId: ID kênh định nghĩa ở trên.
 * @param  Level: STD_HIGH hoặc STD_LOW.
 */
FUNC(void, DIO_CODE) Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level);

/**
 * @brief  Đảo trạng thái logic của một kênh DIO Output (hữu ích cho LED debug).
 * @param  ChannelId: ID kênh định nghĩa ở trên.
 */
FUNC(void, DIO_CODE) Dio_FlipChannel(Dio_ChannelType ChannelId);

#endif /* DIO_WRAPPER_H */
