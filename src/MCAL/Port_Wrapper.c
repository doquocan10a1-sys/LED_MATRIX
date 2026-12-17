#include "Port_Wrapper.h"
#include "sdk_project_config.h"

/* =========================================================================
 * PUBLIC API IMPLEMENTATIONS
 * ========================================================================= */

FUNC(void, PORT_CODE) Port_Init(void)
{
    /* Nạp cấu hình toàn bộ các chân (PTD8 LED, PTC12/13 Button, LPUART...)
     * từ mảng sinh tự động trong file pin_mux.c của thư mục board/ */
    (void)PINS_DRV_Init(NUM_OF_CONFIGURED_PINS0, g_pin_mux_InitConfigArr0);
}
