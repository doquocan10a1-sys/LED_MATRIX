#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef bool boolean;
#ifndef TRUE
#define TRUE  true
#endif
#ifndef FALSE
#define FALSE false
#endif
/* =========================================================================
 * 1. STANDARD RETURN & BOOLEAN TYPES
 * ========================================================================= */
typedef uint8_t         Std_ReturnType;

#define E_OK            ((Std_ReturnType)0x00U)
#define E_NOT_OK        ((Std_ReturnType)0x01U)

#define STD_HIGH        (0x01U)
#define STD_LOW         (0x00U)

#define STD_ACTIVE      (0x01U)
#define STD_IDLE        (0x00U)

#define STD_ON          (0x01U)
#define STD_OFF         (0x00U)

#ifndef NULL_PTR
#define NULL_PTR        ((void *)0)
#endif

/* =========================================================================
 * 2. AUTOSAR COMPILER ABSTRACTION & MEMORY CLASSES
 * ========================================================================= */
#define FUNC(rettype, memclass)                         rettype
#define P2VAR(ptrtype, memclass, ptrclass)              ptrtype *
#define P2CONST(ptrtype, memclass, ptrclass)            const ptrtype *
#define CONSTP2VAR(ptrtype, memclass, ptrclass)         ptrtype * const
#define CONSTP2CONST(ptrtype, memclass, ptrclass)       const ptrtype * const

/* Memory Classes - 02_MCAL */
#define MCU_CODE
#define PORT_CODE
#define DIO_CODE
#define GPT_CODE
#define UART_CODE

/* Memory Classes - 03_BSW (Services, IoHwAb, CDD) */
#define ECUM_CODE
#define OS_CODE
#define IOHWAB_CODE
#define CDD_WS2812_CODE
#define CDD_UARTRING_CODE

/* Memory Classes - 04_RTE & 05_SWC */
#define RTE_CODE
#define SWC_LIDAR_CODE
#define SWC_CAM_CODE
#define SWC_MODECTRL_CODE
#define SWC_ADBFUSION_CODE

#endif /* STD_TYPES_H */
