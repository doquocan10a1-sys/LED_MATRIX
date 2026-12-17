#include "Os_Tiny.h"
#include "Cdd_UartRing.h"
#include "IoHwAb.h"

/* Application SWC Headers (Khớp 100% tên file trong src/APPLICATION) */
#include "Swc_ModeCtrl.h"
#include "Swc_CamMgr.h"
#include "Swc_LidarMgr.h"
#include "Swc_AdbFusion.h"

static void Os_Task_BackgroundFast(void)
{
    /* 1. Bảo vệ luồng nhận eDMA & cập nhật chống dội nút nhấn PTC12/PTC13 */
    Cdd_UartRing_MainFunction();
    IoHwAb_MainFunction();

    /* 2. Cập nhật chế độ đèn (PHA / COT / FOG) */
    Swc_ModeCtrl_Runnable();

    /* 3. Hút dữ liệu khung hình ESP32-CAM trước khi chốt vòng quét LiDAR */
    Swc_CamMgr_Runnable();

    /* 4. Phân tích gói tin LiDAR; khi qua vùng chết >250° sẽ kích hoạt Fusion & LED */
    Swc_LidarMgr_Runnable();

    /* 5. Heartbeat: runnable tu dem du 1000 ms, goi moi vong de thu lai khi TX ban */
    Swc_AdbFusion_HeartbeatRunnable();
}

FUNC(void, OS_CODE) StartOS(void)
{
    for (;;)
    {
        Os_Task_BackgroundFast();
    }
}
