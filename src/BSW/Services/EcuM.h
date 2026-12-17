#ifndef ECUM_H
#define ECUM_H

#include "Std_Types.h"

/* =========================================================================
 * PUBLIC API PROTOTYPES (BSW SERVICES - ECUM)
 * ========================================================================= */

/**
 * @brief  Khởi tạo toàn bộ hệ thống theo đúng trình tự phân tầng AUTOSAR:
 *         1. MCAL (Mcu -> Port -> Gpt -> Uart/eDMA)
 *         2. BSW CDD & IoHwAb (Cdd_Ws2812 -> IoHwAb -> Cdd_UartRing)
 *         3. RTE & Application SWCs (ModeCtrl -> Cam -> Lidar -> AdbFusion)
 *         4. Gửi lệnh khởi động LiDAR ("startlds$") sau khi đã mở luồng nhận.
 */
FUNC(void, ECUM_CODE) EcuM_Init(void);

#endif /* ECUM_H */
