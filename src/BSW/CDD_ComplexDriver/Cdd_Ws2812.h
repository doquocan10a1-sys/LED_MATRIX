#ifndef CDD_WS2812_H
#define CDD_WS2812_H

#include "Std_Types.h"

/* =========================================================================
 * WS2812 LED STRIP CONFIGURATION
 * ========================================================================= */
#define CDD_WS2812_NUM_LEDS     256U

/* =========================================================================
 * PUBLIC API PROTOTYPES (BSW - CDD WS2812)
 * ========================================================================= */

/**
 * @brief  Khởi tạo chân PTD8 mức thấp và xóa toàn bộ bộ đệm 256 bóng về 0 (tắt).
 */
FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_Init(void);

/**
 * @brief  Xóa toàn bộ bộ đệm màu về 0 (tắt hết LED trong RAM, chưa xuất ra chân).
 */
FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_ClearAll(void);

/**
 * @brief  Gán màu RGB cho 1 bóng LED theo chỉ số trên chuỗi (0..255).
 * @note   Hàm tự động chuyển đổi sang thứ tự GRB của chip WS2812.
 */
FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_SetPixelRgb(uint16_t Index, uint8_t R, uint8_t G, uint8_t B);

/**
 * @brief  Xuất toàn bộ 256 bóng từ RAM ra chân PTD8 bằng bit-banging Assembly.
 * @note   Tắt ngắt toàn cục trong ~8ms để đảm bảo timing 800kHz.
 */
FUNC(void, CDD_WS2812_CODE) Cdd_Ws2812_Flush(void);

#endif /* CDD_WS2812_H */
