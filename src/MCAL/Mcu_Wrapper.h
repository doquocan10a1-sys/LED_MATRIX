#ifndef MCU_WRAPPER_H
#define MCU_WRAPPER_H

#include "Std_Types.h"

/* Tần số xung nhịp lõi dự phòng (80 MHz SPLL trên S32K144) */
#define MCU_DEFAULT_CORE_CLK_HZ     (80000000UL)

/* =========================================================================
 * PUBLIC API PROTOTYPES (MCAL - MCU)
 * ========================================================================= */

/**
 * @brief  Khởi tạo toàn bộ cây xung nhịp (Clock Tree) theo cấu hình .mex.
 * @note   Chỉ được gọi 1 lần duy nhất bởi EcuM_Init() lúc khởi động.
 */
FUNC(void, MCU_CODE) Mcu_Init(void);

/**
 * @brief  Lấy tần số xung nhịp lõi (CORE_CLK) hiện tại tính bằng Hz.
 * @return Tần số CORE_CLK (Hz), mặc định 80,000,000 Hz nếu đọc lỗi.
 */
FUNC(uint32_t, MCU_CODE) Mcu_GetCoreClockHz(void);

/**
 * @brief  Lấy tần số xung nhịp ngoại vi (BUS_CLK) hiện tại tính bằng Hz.
 * @return Tần số BUS_CLK (Hz), mặc định 40,000,000 Hz nếu đọc lỗi.
 */
FUNC(uint32_t, MCU_CODE) Mcu_GetBusClockHz(void);

#endif /* MCU_WRAPPER_H */
