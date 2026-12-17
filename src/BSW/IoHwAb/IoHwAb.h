/*Đọc nút nhấn chống dội (PTC13 chuyển chế độ Pha/Cốt và PTC12 bật Sương mù):
 * Trả về sự kiện cạnh nhấn (TRUE duy nhất 1 lần mỗi khi nhấn) cho Swc_ModeCtrl.

Ánh xạ phần cứng dải LED 24 bóng + 2 bóng phụ (103, 168):
 Nhận mặt nạ 24-bit (off_mask, red_mask) và chế độ đèn hiện tại từ tầng trên, quy đổi ra màu RGB tương ứng rồi đẩy xuống Cdd_Ws2812.

Giao diện truyền thông xuất (TX) cho LiDAR và Debug Log:
Gửi chuỗi khởi động "startlds$" cho LiDAR (UART_CHANNEL_LIDAR) và gửi bản tin log bất đồng bộ ra PC (UART_CHANNEL_CAM TX).

*/
#ifndef IOHWAB_H
#define IOHWAB_H

#include "Std_Types.h"

/* =========================================================================
 * HARDWARE ABSTRACTION DEFINITIONS & TYPES
 * ========================================================================= */
#define IOHWAB_LED_NUM_COLS         6U
#define IOHWAB_LED_BULBS_PER_COL    4U

/* Bit của bóng (cột col, bóng bulb) trong mặt nạ 24-bit */
#define IOHWAB_CELL_BIT(col, bulb)  (1UL << (((uint32_t)(col) * IOHWAB_LED_BULBS_PER_COL) + (uint32_t)(bulb)))

/* Chế độ đèn hệ thống (dùng chung giữa IoHwAb và các SWC) */
typedef enum
{
    IOHWAB_MODE_PHA = 0U,   /* Chế độ Pha: 24 bóng chạy fusion + 2 bóng phụ sáng 60% */
    IOHWAB_MODE_COT = 1U,   /* Chế độ Cốt: 24 bóng tắt (hoặc fusion) + 2 bóng phụ 100% */
    IOHWAB_MODE_FOG = 2U    /* Chế độ Sương mù: 24 bóng tắt + 2 bóng phụ màu cam (255,168,0) */
} IoHwAb_LightModeType;

/* =========================================================================
 * PUBLIC API PROTOTYPES (BSW - IOHWAB)
 * ========================================================================= */

/**
 * @brief  Khởi tạo trạng thái ban đầu của bộ lọc chống dội 2 nút nhấn PTC13, PTC12.
 */
FUNC(void, IOHWAB_CODE) IoHwAb_Init(void);

/**
 * @brief  Cập nhật trạng thái nút nhấn chống dội (gọi định kỳ trong vòng lặp chính).
 */
FUNC(void, IOHWAB_CODE) IoHwAb_MainFunction(void);

/**
 * @brief  Kiểm tra sự kiện nhấn nút chuyển chế độ Pha <-> Cốt / Thoát Sương mù (PTC13).
 * @return TRUE đúng 1 lần khi phát hiện cạnh nhấn hợp lệ, FALSE nếu không.
 */
FUNC(boolean, IOHWAB_CODE) IoHwAb_GetModeButtonPressedEvent(void);

/**
 * @brief  Kiểm tra sự kiện nhấn nút bật chế độ Sương mù (PTC12).
 * @return TRUE đúng 1 lần khi phát hiện cạnh nhấn hợp lệ, FALSE nếu không.
 */
FUNC(boolean, IOHWAB_CODE) IoHwAb_GetFogButtonPressedEvent(void);

/**
 * @brief  Ánh xạ mặt nạ 24 bóng chính + trạng thái 2 bóng phụ ra dải WS2812 (PTD8).
 * @param  Mode: Chế độ đèn hiện tại (PHA, COT, FOG).
 * @param  MatrixActive: TRUE nếu 24 bóng chính được phép hiển thị fusion.
 * @param  OffMask: Mặt nạ 24-bit các bóng cần tắt (khoét tối).
 * @param  RedMask: Mặt nạ 24-bit các bóng cảnh báo màu đỏ.
 */
FUNC(void, IOHWAB_CODE) IoHwAb_UpdateHeadlightMatrix(IoHwAb_LightModeType Mode,
                                                     boolean MatrixActive,
                                                     uint32_t OffMask,
                                                     uint32_t RedMask);

/**
 * @brief  Gửi lệnh khởi động quay quét tới cảm biến LiDAR 2D.
 */
FUNC(Std_ReturnType, IOHWAB_CODE) IoHwAb_LidarSendStartCommand(void);

/**
 * @brief  Kiểm tra kênh truyền Debug Log ra PC có đang rảnh không.
 */
FUNC(boolean, IOHWAB_CODE) IoHwAb_IsDebugLogTxIdle(void);

/**
 * @brief  Gửi chuỗi ký tự Debug Log ra PC (Non-blocking qua eDMA/Ngắt).
 */
FUNC(Std_ReturnType, IOHWAB_CODE) IoHwAb_SendDebugLog(P2CONST(char, AUTOMATIC, IOHWAB_CODE) StrPtr,
                                                    uint16_t Length);

#endif /* IOHWAB_H */
