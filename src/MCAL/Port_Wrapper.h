#ifndef PORT_WRAPPER_H
#define PORT_WRAPPER_H

#include "Std_Types.h"

/* =========================================================================
 * PUBLIC API PROTOTYPES (MCAL - PORT)
 * ========================================================================= */

/**
 * @brief  Khởi tạo toàn bộ cấu hình chân vật lý (Pin Mux, hướng I/O, Pull-up)
 *         theo bảng cấu hình sinh ra từ công cụ Pins (.mex).
 * @note   Chỉ được gọi 1 lần duy nhất bởi EcuM_Init() sau Mcu_Init().
 */
FUNC(void, PORT_CODE) Port_Init(void);

#endif /* PORT_WRAPPER_H */
