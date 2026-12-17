#ifndef OS_TINY_H
#define OS_TINY_H

#include "Std_Types.h"

/* =========================================================================
 * PUBLIC API PROTOTYPES (BSW SERVICES - OS)
 * ========================================================================= */

/**
 * @brief  Khởi động hệ điều hành và chạy vòng lặp lập lịch các Task mãi mãi.
 * @note   Hàm này không bao giờ trả về (gọi ở cuối hàm main).
 */
FUNC(void, OS_CODE) StartOS(void);

#endif /* OS_H */
