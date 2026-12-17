#include "Cdd_UartRing.h"

/* =========================================================================
 * PRIVATE DATA & RING BUFFER INSTANCES
 * ========================================================================= */
#define CDD_LIDAR_RING_MASK     (CDD_LIDAR_RING_SIZE - 1U)
#define CDD_CAM_RING_MASK       (CDD_CAM_RING_SIZE - 1U)

/* Bộ đệm LiDAR (Producer: ISR eDMA -> Consumer: Swc_Lidar) */
static volatile uint8_t  Cdd_LidarBuf[CDD_LIDAR_RING_SIZE];
static volatile uint16_t Cdd_LidarHead = 0U;
static volatile uint16_t Cdd_LidarTail = 0U;
static volatile uint32_t Cdd_LidarOvf  = 0U;

/* Bộ đệm Camera (Producer: ISR eDMA -> Consumer: Swc_Camera) */
static volatile uint8_t  Cdd_CamBuf[CDD_CAM_RING_SIZE];
static volatile uint16_t Cdd_CamHead   = 0U;
static volatile uint16_t Cdd_CamTail   = 0U;
static volatile uint32_t Cdd_CamOvf    = 0U;

/* =========================================================================
 * PRIVATE CALLBACK (PRODUCER - Chạy trong ngữ cảnh ngắt eDMA)
 * ========================================================================= */

static void Cdd_UartRing_RxCallback(Uart_ChannelType ChannelId, uint8_t RxByte)
{
    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        uint16_t next = (uint16_t)((Cdd_LidarHead + 1U) & CDD_LIDAR_RING_MASK);
        if (next != Cdd_LidarTail)
        {
            Cdd_LidarBuf[Cdd_LidarHead] = RxByte;
            Cdd_LidarHead = next;
        }
        else
        {
            Cdd_LidarOvf++;
        }
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        uint16_t next = (uint16_t)((Cdd_CamHead + 1U) & CDD_CAM_RING_MASK);
        if (next != Cdd_CamTail)
        {
            Cdd_CamBuf[Cdd_CamHead] = RxByte;
            Cdd_CamHead = next;
        }
        else
        {
            Cdd_CamOvf++;
        }
    }
}

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_Init(void)
{
    Cdd_LidarHead = 0U;
    Cdd_LidarTail = 0U;
    Cdd_LidarOvf  = 0U;

    Cdd_CamHead   = 0U;
    Cdd_CamTail   = 0U;
    Cdd_CamOvf    = 0U;

    Uart_RegisterRxCallback(UART_CHANNEL_LIDAR, Cdd_UartRing_RxCallback);
    Uart_RegisterRxCallback(UART_CHANNEL_CAM,   Cdd_UartRing_RxCallback);

    (void)Uart_StartReceive(UART_CHANNEL_LIDAR);
    (void)Uart_StartReceive(UART_CHANNEL_CAM);
}

FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_MainFunction(void)
{
    Uart_RxGuard(UART_CHANNEL_LIDAR);
    Uart_RxGuard(UART_CHANNEL_CAM);
}

FUNC(uint16_t, CDD_UARTRING_CODE) Cdd_UartRing_GetCount(Uart_ChannelType ChannelId)
{
    uint16_t count = 0U;

    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        count = (uint16_t)((Cdd_LidarHead - Cdd_LidarTail) & CDD_LIDAR_RING_MASK);
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        count = (uint16_t)((Cdd_CamHead - Cdd_CamTail) & CDD_CAM_RING_MASK);
    }

    return count;
}

FUNC(uint8_t, CDD_UARTRING_CODE) Cdd_UartRing_Peek(Uart_ChannelType ChannelId, uint16_t Offset)
{
    uint8_t val = 0U;

    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        val = Cdd_LidarBuf[(Cdd_LidarTail + Offset) & CDD_LIDAR_RING_MASK];
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        val = Cdd_CamBuf[(Cdd_CamTail + Offset) & CDD_CAM_RING_MASK];
    }

    return val;
}

FUNC(boolean, CDD_UARTRING_CODE) Cdd_UartRing_PopByte(Uart_ChannelType ChannelId,
                                                      P2VAR(uint8_t, AUTOMATIC, CDD_UARTRING_CODE) ByteOut)
{
    boolean hasData = FALSE;

    if (ByteOut == NULL_PTR)
    {
        return FALSE;
    }

    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        if (Cdd_LidarTail != Cdd_LidarHead)
        {
            *ByteOut = Cdd_LidarBuf[Cdd_LidarTail];
            Cdd_LidarTail = (uint16_t)((Cdd_LidarTail + 1U) & CDD_LIDAR_RING_MASK);
            hasData = TRUE;
        }
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        if (Cdd_CamTail != Cdd_CamHead)
        {
            *ByteOut = Cdd_CamBuf[Cdd_CamTail];
            Cdd_CamTail = (uint16_t)((Cdd_CamTail + 1U) & CDD_CAM_RING_MASK);
            hasData = TRUE;
        }
    }

    return hasData;
}

FUNC(void, CDD_UARTRING_CODE) Cdd_UartRing_Consume(Uart_ChannelType ChannelId, uint16_t Count)
{
    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        Cdd_LidarTail = (uint16_t)((Cdd_LidarTail + Count) & CDD_LIDAR_RING_MASK);
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        Cdd_CamTail = (uint16_t)((Cdd_CamTail + Count) & CDD_CAM_RING_MASK);
    }
}

FUNC(uint32_t, CDD_UARTRING_CODE) Cdd_UartRing_GetOverflowCount(Uart_ChannelType ChannelId)
{
    uint32_t ovf = 0U;

    if (ChannelId == UART_CHANNEL_LIDAR)
    {
        ovf = Cdd_LidarOvf;
    }
    else if (ChannelId == UART_CHANNEL_CAM)
    {
        ovf = Cdd_CamOvf;
    }

    return ovf;
}

FUNC(uint32_t, CDD_UARTRING_CODE) Cdd_UartRing_GetErrorCount(Uart_ChannelType ChannelId)
{
    return Uart_GetErrorCount(ChannelId);
}
