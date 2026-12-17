#include "EcuM.h"

/* 1. MCAL Headers */
#include "Mcu_Wrapper.h"
#include "Port_Wrapper.h"
#include "Gpt_Wrapper.h"
#include "Uart_Wrapper.h"

/* 2. BSW Headers */
#include "Cdd_Ws2812.h"
#include "Cdd_UartRing.h"
#include "IoHwAb.h"

/* 3. RTE Header */
#include "Rte.h"

/* 4. Application SWC Headers (Khớp 100% tên file trong src/APPLICATION) */
#include "Swc_ModeCtrl.h"
#include "Swc_CamMgr.h"
#include "Swc_LidarMgr.h"
#include "Swc_AdbFusion.h"

FUNC(void, ECUM_CODE) EcuM_Init(void)
{
    /* Giai đoạn 1: Khởi tạo vi điều khiển và ngoại vi phần cứng (MCAL) */
    Mcu_Init();
    Port_Init();
    Gpt_Init();
    Uart_Init();

    /* Giai đoạn 2: Khởi tạo Complex Drivers và lớp trừu tượng phần cứng (BSW) */
    Cdd_Ws2812_Init();
    IoHwAb_Init();

    /* Giai đoạn 3: Khởi tạo bộ đệm RTE và trạng thái ban đầu các SWC */
    Rte_Init();
    Swc_ModeCtrl_Init();
    Swc_CamMgr_Init();
    Swc_LidarMgr_Init();
    Swc_AdbFusion_Init();

    /* Giai đoạn 4: Kích hoạt eDMA Ring Buffer trước khi gửi lệnh quay LiDAR */
    Cdd_UartRing_Init();
    (void)IoHwAb_LidarSendStartCommand();
}
