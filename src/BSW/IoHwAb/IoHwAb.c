#include "IoHwAb.h"
#include "App_Cfg.h"
#include "Dio_Wrapper.h"
#include "Gpt_Wrapper.h"
#include "Uart_Wrapper.h"
#include "Cdd_Ws2812.h"

/* =========================================================================
 * HARDWARE TUNING PARAMETERS (Khớp 100% thông số bản bare-metal)
 * ========================================================================= */
/* Cấu hình nút nhấn */
#define IOHWAB_BTN_MODE_ACTIVE_LEVEL    APP_BTN_MODE_ACTIVE_LEVEL
#define IOHWAB_BTN_FOG_ACTIVE_LEVEL     APP_BTN_FOG_ACTIVE_LEVEL
#define IOHWAB_BTN_DEBOUNCE_MS          30U

/* Cấu hình độ sáng và màu sắc LED */
#define IOHWAB_LED_WHITE_BRIGHTNESS     255U
#define IOHWAB_LED_RED_BRIGHTNESS       255U

#define IOHWAB_AUX_LED_COUNT            2U
#define IOHWAB_AUX_LED_A_IDX            APP_AUX_LED_A_IDX
#define IOHWAB_AUX_LED_B_IDX            APP_AUX_LED_B_IDX

#define IOHWAB_AUX_PHA_PCT              APP_AUX_PHA_PCT
#define IOHWAB_AUX_COT_PCT              APP_AUX_COT_PCT
#define IOHWAB_AUX_PHA_LEVEL            ((uint8_t)(((255U * IOHWAB_AUX_PHA_PCT) + 50U) / 100U))
#define IOHWAB_AUX_COT_LEVEL            ((uint8_t)(((255U * IOHWAB_AUX_COT_PCT) + 50U) / 100U))

#define IOHWAB_FOG_COLOR_R              APP_FOG_COLOR_R
#define IOHWAB_FOG_COLOR_G              APP_FOG_COLOR_G
#define IOHWAB_FOG_COLOR_B              APP_FOG_COLOR_B

/* Lệnh khởi động LiDAR */
#define IOHWAB_LIDAR_START_CMD          "startlds$"

/* =========================================================================
 * PRIVATE HARDWARE MAPPING TABLES
 * ========================================================================= */

/* Bảng ánh xạ [cột 0..5][bóng 0..3] sang chỉ số vật lý (0..255) trên chuỗi WS2812 */
static const uint16_t IoHwAb_LedZoneIdx[IOHWAB_LED_NUM_COLS][IOHWAB_LED_BULBS_PER_COL] =
{
    {   0U,   2U,   4U,   6U },     /* Cột 1  */
    {  32U,  34U,  36U,  38U },     /* Cột 5  */
    {  64U,  66U,  68U,  70U },     /* Cột 9  */
    { 191U, 189U, 187U, 185U },     /* Cột 24 */
    { 223U, 221U, 219U, 217U },     /* Cột 28 */
    { 255U, 253U, 251U, 249U }      /* Cột 32 */
};

static const uint16_t IoHwAb_AuxLedIdx[IOHWAB_AUX_LED_COUNT] =
{
    IOHWAB_AUX_LED_A_IDX,
    IOHWAB_AUX_LED_B_IDX
};

/* Cấu trúc lọc chống dội nút nhấn */
typedef struct
{
    Dio_ChannelType channel;
    Dio_LevelType   activeLevel;
    boolean         stable;
    boolean         lastRaw;
    boolean         pressedEvent;
    uint32_t        t0;
} IoHwAb_BtnStateType;

static IoHwAb_BtnStateType IoHwAb_BtnMode;
static IoHwAb_BtnStateType IoHwAb_BtnFog;

/* =========================================================================
 * PRIVATE HELPER FUNCTIONS
 * ========================================================================= */

static void IoHwAb_ButtonInitSingle(P2VAR(IoHwAb_BtnStateType, AUTOMATIC, IOHWAB_CODE) Btn,
                                    Dio_ChannelType Channel,
                                    Dio_LevelType ActiveLevel,
                                    uint32_t NowMs)
{
    Dio_LevelType pinLevel = Dio_ReadChannel(Channel);
    boolean raw = (pinLevel == ActiveLevel) ? TRUE : FALSE;

    Btn->channel      = Channel;
    Btn->activeLevel  = ActiveLevel;
    Btn->lastRaw      = raw;
    Btn->stable       = raw;
    Btn->pressedEvent = FALSE;
    Btn->t0           = NowMs;
}

static void IoHwAb_ButtonPollSingle(P2VAR(IoHwAb_BtnStateType, AUTOMATIC, IOHWAB_CODE) Btn,
                                    uint32_t NowMs)
{
    Dio_LevelType pinLevel = Dio_ReadChannel(Btn->channel);
    boolean raw = (pinLevel == Btn->activeLevel) ? TRUE : FALSE;

    if (raw != Btn->lastRaw)
    {
        Btn->lastRaw = raw;
        Btn->t0      = NowMs;
    }
    else if ((raw != Btn->stable) && ((NowMs - Btn->t0) >= IOHWAB_BTN_DEBOUNCE_MS))
    {
        Btn->stable = raw;
        if (raw == TRUE)
        {
            Btn->pressedEvent = TRUE;
        }
    }
}

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, IOHWAB_CODE) IoHwAb_Init(void)
{
    uint32_t now = Gpt_GetTimeMs();

    IoHwAb_ButtonInitSingle(&IoHwAb_BtnMode, DIO_CHANNEL_BTN_SW3, IOHWAB_BTN_MODE_ACTIVE_LEVEL, now);
    IoHwAb_ButtonInitSingle(&IoHwAb_BtnFog,  DIO_CHANNEL_BTN_SW2, IOHWAB_BTN_FOG_ACTIVE_LEVEL,  now);
}

FUNC(void, IOHWAB_CODE) IoHwAb_MainFunction(void)
{
    uint32_t now = Gpt_GetTimeMs();

    IoHwAb_ButtonPollSingle(&IoHwAb_BtnMode, now);
    IoHwAb_ButtonPollSingle(&IoHwAb_BtnFog,  now);
}

FUNC(boolean, IOHWAB_CODE) IoHwAb_GetModeButtonPressedEvent(void)
{
    boolean evt = IoHwAb_BtnMode.pressedEvent;
    IoHwAb_BtnMode.pressedEvent = FALSE;
    return evt;
}

FUNC(boolean, IOHWAB_CODE) IoHwAb_GetFogButtonPressedEvent(void)
{
    boolean evt = IoHwAb_BtnFog.pressedEvent;
    IoHwAb_BtnFog.pressedEvent = FALSE;
    return evt;
}

FUNC(void, IOHWAB_CODE) IoHwAb_UpdateHeadlightMatrix(IoHwAb_LightModeType Mode,
                                                     boolean MatrixActive,
                                                     uint32_t OffMask,
                                                     uint32_t RedMask)
{
    uint8_t col;
    uint8_t bulb;
    uint8_t auxIdx;

    Cdd_Ws2812_ClearAll();

    /* 1. Cập nhật 24 bóng chính */
    if (MatrixActive == TRUE)
    {
        for (col = 0U; col < IOHWAB_LED_NUM_COLS; col++)
        {
            for (bulb = 0U; bulb < IOHWAB_LED_BULBS_PER_COL; bulb++)
            {
                uint32_t bit = IOHWAB_CELL_BIT(col, bulb);
                uint16_t physIdx = IoHwAb_LedZoneIdx[col][bulb];

                if ((OffMask & bit) != 0U)
                {
                    /* Khoét tối: giữ nguyên (0, 0, 0) */
                }
                else if ((RedMask & bit) != 0U)
                {
                    /* Cảnh báo LiDAR-only: màu đỏ */
                    Cdd_Ws2812_SetPixelRgb(physIdx, IOHWAB_LED_RED_BRIGHTNESS, 0U, 0U);
                }
                else
                {
                    /* Chiếu sáng bình thường: màu trắng */
                    Cdd_Ws2812_SetPixelRgb(physIdx,
                                           IOHWAB_LED_WHITE_BRIGHTNESS,
                                           IOHWAB_LED_WHITE_BRIGHTNESS,
                                           IOHWAB_LED_WHITE_BRIGHTNESS);
                }
            }
        }
    }

    /* 2. Cập nhật 2 bóng phụ (103 và 168) theo chế độ đèn */
    for (auxIdx = 0U; auxIdx < IOHWAB_AUX_LED_COUNT; auxIdx++)
    {
        uint16_t physIdx = IoHwAb_AuxLedIdx[auxIdx];

        if (Mode == IOHWAB_MODE_FOG)
        {
            Cdd_Ws2812_SetPixelRgb(physIdx, IOHWAB_FOG_COLOR_R, IOHWAB_FOG_COLOR_G, IOHWAB_FOG_COLOR_B);
        }
        else if (Mode == IOHWAB_MODE_COT)
        {
            Cdd_Ws2812_SetPixelRgb(physIdx, IOHWAB_AUX_COT_LEVEL, IOHWAB_AUX_COT_LEVEL, IOHWAB_AUX_COT_LEVEL);
        }
        else
        {
            Cdd_Ws2812_SetPixelRgb(physIdx, IOHWAB_AUX_PHA_LEVEL, IOHWAB_AUX_PHA_LEVEL, IOHWAB_AUX_PHA_LEVEL);
        }
    }

    /* 3. Xuất toàn bộ khung màu ra dải LED qua PTD8 */
    Cdd_Ws2812_Flush();
}

FUNC(Std_ReturnType, IOHWAB_CODE) IoHwAb_LidarSendStartCommand(void)
{
    static const uint8_t startCmd[] = IOHWAB_LIDAR_START_CMD;
    return Uart_TransmitAsync(UART_CHANNEL_LIDAR, startCmd, (uint16_t)(sizeof(startCmd) - 1U));
}

FUNC(boolean, IOHWAB_CODE) IoHwAb_IsDebugLogTxIdle(void)
{
    return Uart_IsTxIdle(UART_CHANNEL_CAM);
}

FUNC(Std_ReturnType, IOHWAB_CODE) IoHwAb_SendDebugLog(P2CONST(char, AUTOMATIC, IOHWAB_CODE) StrPtr,
                                                    uint16_t Length)
{
    return Uart_TransmitAsync(UART_CHANNEL_CAM, (P2CONST(uint8_t, AUTOMATIC, IOHWAB_CODE))StrPtr, Length);
}
