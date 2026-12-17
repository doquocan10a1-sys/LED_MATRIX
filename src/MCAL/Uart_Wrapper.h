#ifndef UART_WRAPPER_H
#define UART_WRAPPER_H

#include "Std_Types.h"

/* =========================================================================
 * UART CHANNEL DEFINITIONS (ID kênh phần cứng)
 * ========================================================================= */
typedef uint8_t Uart_ChannelType;

#define UART_CHANNEL_LIDAR      ((Uart_ChannelType)0U)   /* INST_LPUART_1 (LPUART2: LiDAR TX/RX) */
#define UART_CHANNEL_CAM        ((Uart_ChannelType)1U)   /* INST_LPUART1  (LPUART1: CAM RX + Log TX) */
#define UART_CHANNEL_MAX        ((Uart_ChannelType)2U)

/* Con trỏ hàm Callback báo lên tầng trên (Cdd_UartRing) khi nhận xong 1 byte */
typedef void (*Uart_RxCallbackType)(Uart_ChannelType ChannelId, uint8_t RxByte);

/* =========================================================================
 * PUBLIC API PROTOTYPES (MCAL - UART)
 * ========================================================================= */

/**
 * @brief  Khởi tạo eDMA và các kênh LPUART theo cấu hình .mex.
 * @note   Chỉ được gọi 1 lần duy nhất bởi EcuM_Init().
 */
FUNC(void, UART_CODE) Uart_Init(void);

/**
 * @brief  Đăng ký hàm callback xử lý byte nhận được cho từng kênh.
 */
FUNC(void, UART_CODE) Uart_RegisterRxCallback(Uart_ChannelType ChannelId,
                                              Uart_RxCallbackType Callback);

/**
 * @brief  Bắt đầu nhận dữ liệu liên tục (1 byte/lần nạp vào RingBuffer).
 */
FUNC(Std_ReturnType, UART_CODE) Uart_StartReceive(Uart_ChannelType ChannelId);

/**
 * @brief  Tự động kích hoạt lại luồng nhận nếu UART bị ngắt do lỗi Overrun/Framing.
 */
FUNC(void, UART_CODE) Uart_RxGuard(Uart_ChannelType ChannelId);

/**
 * @brief  Gửi chuỗi byte qua UART (Non-blocking bằng Ngắt/eDMA, khớp bản bare-metal).
 */
FUNC(Std_ReturnType, UART_CODE) Uart_TransmitAsync(Uart_ChannelType ChannelId,
                                                   P2CONST(uint8_t, AUTOMATIC, UART_CODE) DataPtr,
                                                   uint16_t Length);

/**
 * @brief  Kiểm tra kênh UART đã truyền xong dữ liệu chưa (dùng cho log_tx_idle).
 */
FUNC(boolean, UART_CODE) Uart_IsTxIdle(Uart_ChannelType ChannelId);

/**
 * @brief  Số lần lỗi phần cứng (Overrun / Framing / Noise) của một kênh.
 */
FUNC(uint32_t, UART_CODE) Uart_GetErrorCount(Uart_ChannelType ChannelId);

#endif /* UART_WRAPPER_H */
