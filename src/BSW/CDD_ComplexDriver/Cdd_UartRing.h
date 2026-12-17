#ifndef CDD_UARTRING_H
#define CDD_UARTRING_H

#include "Std_Types.h"
#include "Uart_Wrapper.h"

/* =========================================================================
 * RING BUFFER CONFIGURATION (Lũy thừa của 2 từ bản bare-metal)
 * ========================================================================= */
#define CDD_LIDAR_RING_SIZE     1024U
#define CDD_CAM_RING_SIZE       512U

/* =========================================================================
 * PUBLIC API PROTOTYPES (BSW - CDD UART RING)
 * ========================================================================= */

/**
 * @brief  Khởi tạo chỉ số head/tail, đăng ký callback với MCAL Uart_Wrapper
 *         và kích hoạt luồng nhận eDMA 1-byte liên tục cho cả 2 kênh.
 */
FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_Init(void);

/**
 * @brief  Hàm bảo vệ luồng nhận (gọi định kỳ trong vòng lặp chính để phục hồi
 *         nếu UART dừng do lỗi phần cứng).
 */
FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_MainFunction(void);

/**
 * @brief  Lấy số lượng byte hiện có trong Ring Buffer (Consumer).
 */
FUNC(uint16_t, CDD_UARTRING_CODE) Cdd_UartRing_GetCount(Uart_ChannelType ChannelId);

/**
 * @brief  Xem trước 1 byte tại vị trí offset tính từ tail mà không xóa khỏi buffer.
 */
FUNC(uint8_t, CDD_UARTRING_CODE) Cdd_UartRing_Peek(Uart_ChannelType ChannelId, uint16_t Offset);

/**
 * @brief  Đọc và rút 1 byte ra khỏi Ring Buffer.
 * @return TRUE nếu đọc thành công, FALSE nếu buffer rỗng.
 */
FUNC(boolean, CDD_UARTRING_CODE) Cdd_UartRing_PopByte(Uart_ChannelType ChannelId,
                                                      P2VAR(uint8_t, AUTOMATIC, CDD_UARTRING_CODE) ByteOut);

/**
 * @brief  Bỏ qua (xóa) N byte tính từ tail (dùng sau khi đã copy trọn 1 gói LiDAR).
 */
FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_Consume(Uart_ChannelType ChannelId, uint16_t Count);

/**
 * @brief  Lấy số lần tràn bộ đệm (Overflow) để xuất ra log Heartbeat [HB].
 */
FUNC(uint32_t, CDD_UARTRING_CODE) Cdd_UartRing_GetOverflowCount(Uart_ChannelType ChannelId);

/**
 * @brief  Lấy số lỗi phần cứng UART để xuất ra log Heartbeat [HB].
 */
FUNC(uint32_t, CDD_UARTRING_CODE) Cdd_UartRing_GetErrorCount(Uart_ChannelType ChannelId);

#endif /* CDD_UARTRING_H */
