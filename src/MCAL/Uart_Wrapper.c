#include "Uart_Wrapper.h"
#include "sdk_project_config.h"

/* =========================================================================
 * PRIVATE VARIABLES & HARDWARE MAPPING
 * ========================================================================= */

typedef struct
{
    uint32_t                      instance;
    lpuart_state_t              * state;
    const lpuart_user_config_t  * config;
} Uart_HwConfigType;

/* Khớp 100% tên biến sinh ra từ file .mex trong project của bạn */
static const Uart_HwConfigType Uart_HwConfig[UART_CHANNEL_MAX] =
{
    [UART_CHANNEL_LIDAR] = { INST_LPUART_1, &lpUartState0,  &lpuart_0_InitConfig0 },
    [UART_CHANNEL_CAM]   = { INST_LPUART1,  &lpuart1_State, &lpuart1_InitConfig0  }
};

static uint8_t Uart_RxSingleByte[UART_CHANNEL_MAX];
static Uart_RxCallbackType Uart_RxCallbacks[UART_CHANNEL_MAX] = { NULL_PTR, NULL_PTR };

/* Bộ đếm lỗi phần cứng (Overrun / Framing / Noise) */
static volatile uint32_t Uart_HwErrorCount[UART_CHANNEL_MAX] = { 0U, 0U };

/* =========================================================================
 * PRIVATE CALLBACK (Xử lý ngắt nội bộ từ NXP LPUART SDK)
 * ========================================================================= */

static void Uart_SdkInternalCallback(void *driverState, uart_event_t event, void *userData)
{
    (void)driverState;
    Uart_ChannelType chId = (Uart_ChannelType)((uintptr_t)userData);

    if (chId >= UART_CHANNEL_MAX)
    {
        return;
    }

    if (event == UART_EVENT_RX_FULL)
    {
        if (Uart_RxCallbacks[chId] != NULL_PTR)
        {
            Uart_RxCallbacks[chId](chId, Uart_RxSingleByte[chId]);
        }

        (void)LPUART_DRV_SetRxBuffer(Uart_HwConfig[chId].instance,
                                     &Uart_RxSingleByte[chId],
                                     1U);
    }
    else if (event == UART_EVENT_ERROR)
    {
        Uart_HwErrorCount[chId]++;
    }
}

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, UART_CODE) Uart_Init(void)
{
    Uart_ChannelType ch;

    /* Khởi tạo eDMA trước vì cấu hình LPUART trong .mex sử dụng kênh DMA */
    (void)EDMA_DRV_Init(&dmaController_State,
                        &dmaController_InitConfig,
                        edmaChnStateArray,
                        edmaChnConfigArray,
                        EDMA_CONFIGURED_CHANNELS_COUNT);

    for (ch = 0U; ch < UART_CHANNEL_MAX; ch++)
    {
        (void)LPUART_DRV_Init(Uart_HwConfig[ch].instance,
                              Uart_HwConfig[ch].state,
                              Uart_HwConfig[ch].config);

        (void)LPUART_DRV_InstallRxCallback(Uart_HwConfig[ch].instance,
                                           Uart_SdkInternalCallback,
                                           (void *)((uintptr_t)ch));
    }
}

FUNC(void, UART_CODE) Uart_RegisterRxCallback(Uart_ChannelType ChannelId,
                                              Uart_RxCallbackType Callback)
{
    if (ChannelId < UART_CHANNEL_MAX)
    {
        Uart_RxCallbacks[ChannelId] = Callback;
    }
}

FUNC(Std_ReturnType, UART_CODE) Uart_StartReceive(Uart_ChannelType ChannelId)
{
    status_t sdkStatus = STATUS_ERROR;

    if (ChannelId < UART_CHANNEL_MAX)
    {
        sdkStatus = LPUART_DRV_ReceiveData(Uart_HwConfig[ChannelId].instance,
                                           &Uart_RxSingleByte[ChannelId],
                                           1U);
    }

    return (sdkStatus == STATUS_SUCCESS) ? E_OK : E_NOT_OK;
}

FUNC(void, UART_CODE) Uart_RxGuard(Uart_ChannelType ChannelId)
{
    if (ChannelId < UART_CHANNEL_MAX)
    {
        if (LPUART_DRV_GetReceiveStatus(Uart_HwConfig[ChannelId].instance, NULL) != STATUS_BUSY)
        {
            (void)LPUART_DRV_ReceiveData(Uart_HwConfig[ChannelId].instance,
                                               &Uart_RxSingleByte[ChannelId],
                                               1U);
        }
    }
}

FUNC(Std_ReturnType, UART_CODE) Uart_TransmitAsync(Uart_ChannelType ChannelId,
                                                   P2CONST(uint8_t, AUTOMATIC, UART_CODE) DataPtr,
                                                   uint16_t Length)
{
    status_t sdkStatus = STATUS_ERROR;

    if ((ChannelId < UART_CHANNEL_MAX) && (DataPtr != NULL_PTR) && (Length > 0U))
    {
        sdkStatus = LPUART_DRV_SendData(Uart_HwConfig[ChannelId].instance,
                                        DataPtr,
                                        (uint32_t)Length);
    }

    return (sdkStatus == STATUS_SUCCESS) ? E_OK : E_NOT_OK;
}

FUNC(boolean, UART_CODE) Uart_IsTxIdle(Uart_ChannelType ChannelId)
{
    boolean isIdle = FALSE;

    if (ChannelId < UART_CHANNEL_MAX)
    {
        isIdle = (LPUART_DRV_GetTransmitStatus(Uart_HwConfig[ChannelId].instance, NULL) != STATUS_BUSY) ? TRUE : FALSE;
    }

    return isIdle;
}

FUNC(uint32_t, UART_CODE) Uart_GetErrorCount(Uart_ChannelType ChannelId)
{
    return (ChannelId < UART_CHANNEL_MAX) ? Uart_HwErrorCount[ChannelId] : 0U;
}
