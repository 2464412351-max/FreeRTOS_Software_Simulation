#ifndef  PORT_H
#define  PORT_H

#include "FreeRTOSconfig.h"
#include "portmacro.h"
#include "projdefs.h"
#include "task.h"

/* Cortex-M3 相关宏定义 */
#define portINITIAL_XPSR (0x01000000)
#define portSTART_ADDRESS_MASK ((StackType_t)0xfffffffeUL)

/*
* 参考资料《STM32F10xxx Cortex-M3 programming manual》4.4.7，百度搜索"PM0056"
* 在Cortex-M中，内核外设SCB中SHPR3寄存器用于设置SysTick和PendSV的异常优先级 
* System handler priority register 3 (SCB_SHPR3) SCB_SHPR3：0xE000 ED20 
* Bits 31:24 PRI_15[7:0]: Priority of system handler 15, SysTick exception 
* Bits 23:16 PRI_14[7:0]: Priority of system handler 14, PendSV 
*/
#define portNVIC_SYSPRI2_REG (*((volatile uint32_t *)0xe000ed20))
#define portNVIC_PENDSV_PRI (((uint32_t)configKERNEL_INTERRUPT_PRIORITY) << 16UL)
#define portNVIC_SYSTICK_PRI (((uint32_t)configKERNEL_INTERRUPT_PRIORITY) << 24UL)

/*
* 参考资料《STM32F10xxx Cortex-M3 programming manual》4.4.7
* 中断控制状态寄存器：0xe000ed04
* Bit 28 PENDSVSET: PendSV 悬起位
*/
#define portNVIC_INT_CTRL_REG (*((volatile uint32_t *)0xe000ed04))
#define portNVIC_PENDSVSET_BIT (1UL << 28UL)
#define portSY_FULL_READ_WRITE (15UL)

/* 触发 PendSV，产生上下文切换 */
#define portYIELD() \
{ \
    portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT; \
    __dsb(portSY_FULL_READ_WRITE); \
    __isb(portSY_FULL_READ_WRITE); \
}

/* 函数声明 */
StackType_t *pxPortInitialiseStack(StackType_t *pxTopOfStack,
                                  TaskFunction_t pxCode,
                                  void *pvParameters);
BaseType_t xPortStartScheduler(void);
void prvStartFirstTask(void);
void vPortSVCHandler(void);
void xPortPendSVHandler(void);

#endif
