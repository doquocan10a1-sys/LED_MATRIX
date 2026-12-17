#ifndef GPT_WRAPPER_H
#define GPT_WRAPPER_H

#include "Std_Types.h"

/* =========================================================================
 * PUBLIC API PROTOTYPES (MCAL - GPT)
 * ========================================================================= */

/**
 * @brief  Khởi tạo bộ đếm thời gian hệ thống sử dụng ARM DWT Cycle Counter.
 * @note   Phải được gọi sau Mcu_Init() để lấy đúng tần số Core Clock.
 */
FUNC(void, GPT_CODE) Gpt_Init(void);

/**
 * @brief  Lấy thời gian hệ thống tính bằng mili-giây (ms) kể từ khi khởi động.
 * @return Số mili-giây đã trôi qua (uint32_t, tự động xử lý tràn 32-bit).
 */
FUNC(uint32_t, GPT_CODE) Gpt_GetTimeMs(void);

/**
 * @brief  Tạo độ trễ chính xác theo số chu kỳ xung nhịp CPU (dùng cho Reset WS2812).
 * @param  Cycles: Số chu kỳ xung nhịp cần trễ.
 */
FUNC(void, GPT_CODE) Gpt_DelayCycles(volatile uint32_t Cycles);

#endif /* GPT_WRAPPER_H */
