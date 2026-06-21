#include "port.h"

static UBaseType_t uxCriticalNesting = 0xaaaaaaaa;
TickType_t xTickCount;

/* SysTick控制寄存器 */
#define portNVIC_SYSTICK_CTRL_REG (*((volatile uint32_t *)0xe000e010))
/* SysTick重装载寄存器寄存器 */
#define portNVIC_SYSTICK_LOAD_REG (*((volatile uint32_t *)0xe000e014))

/* SysTick时钟源选择 */
#ifndef configSYSTICK_CLOCK_HZ
	#define configSYSTICK_CLOCK_HZ configCPU_CLOCK_HZ
	/* 确保SysTick的时钟与内核时钟一致 */
	#define portNVIC_SYSTICK_CLK_BIT (1UL << 2UL)
#else
	#define portNVIC_SYSTICK_CLK_BIT (0)

#endif

#define portNVIC_SYSTICK_INT_BIT    (1UL << 1UL)
#define portNVIC_SYSTICK_ENABLE_BIT	(1UL << 0UL)

void vPortSetupTimerInterrupt(void)
{
	/* 设置重装载寄存器的值 */
	portNVIC_SYSTICK_LOAD_REG = (configSYSTICK_CLOCK_HZ / configTICK_RATE_HZ) - 1UL;

	/* 设置系统定时器的时钟等于内核时钟
	   使能SysTick 定时器中断 
	   使能SysTick 定时器 */ 	
	portNVIC_SYSTICK_CTRL_REG = (portNVIC_SYSTICK_CLK_BIT |
	                            portNVIC_SYSTICK_INT_BIT |
	                            portNVIC_SYSTICK_ENABLE_BIT);	
}

BaseType_t xPortStartScheduler(void)
{
	/* 开启PendSV和SysTick的中断优先级为最低 */
	portNVIC_SYSPRI2_REG |= portNVIC_PENDSV_PRI;
	portNVIC_SYSPRI2_REG |= portNVIC_SYSTICK_PRI;
	
	/* 初始化SysTick */
	vPortSetupTimerInterrupt();
	
	/* 启动第一个任务，不再返回 */
	prvStartFirstTask();
	
	/* 不会来到这里 */
	return 0;
}
/* 
* 参考资料《STM32F10xxx Cortex-M3 programming manual》4.4.3，百度搜索"PM0056"可以找到这个文档 
* 在Cortex-M中，内核外设SCB的地址范围为：0xE000ED00-0xE000ED3F 
* 0xE000ED08为SCB中的VTOR寄存器，该寄存器存放向量表的起始地址，向量表的起始地址就是MSP的地址 
*/ 
__asm void prvStartFirstTask(void)
{
	PRESERVE8
    /* 在Cortex-M中，0xE000ED08是SCB_VTOR寄存器的地址，
       里面存放向量表的起始地址，向量表的起始地址就是MSP的地址 */ 	
	ldr r0, =0xE000ED08;
	ldr r0, [r0]
	ldr r0, [r0]
	
	/* 初始化栈指针msp的值 */
	msr msp, r0;
	
	/* 使能全局中断 */
	cpsie i
	cpsie f
	dsb
	isb
	
	/* 调用SVC去启动第一个任务 */
	svc 0
	nop
	nop
}

__asm void vPortSVCHandler(void)
{
	extern pxCurrentTCB;
	
	PRESERVE8
	
	ldr r3, = pxCurrentTCB
	ldr r1, [r3]
	ldr r0, [r1]
	ldmia r0!, {r4-r11}
	msr psp, r0
	isb
	mov r0, #0
	msr basepri, r0
	orr r14, #0xd
	
	bx r14
}

__asm void xPortPendSVHandler(void)
{
	extern pxCurrentTCB;
	extern vTaskSwitchContext;
	
	PRESERVE8
	
	mrs r0, psp
	isb
	
	ldr r3, = pxCurrentTCB
	ldr r2, [r3]
	
	stmdb r0!, {r4-r11}
	str r0, [r2]
	
	stmdb sp!, {r3, r14}
	mov r0, #configMAX_SYSCALL_INTERRUPT_PRIORITY
	msr basepri, r0
	dsb
	isb
	bl vTaskSwitchContext
	mov r0, #0
	msr basepri, r0
	ldmia sp!, {r3, r14}
	
	ldr r1, [r3]
	ldr r0, [r1]
	ldmia r0!, {r4-r11}
	msr psp, r0
	isb 
	bx r14
	nop
}

static void prvTaskExitError(void)
{
	/* 任务停止在这里 */
	for(;;);
}

StackType_t *pxPortInitialiseStack(StackType_t *pxTopOfStack,
								   TaskFunction_t pxCode,
								   void *pvParameters)
{
	/* 异常发生时，自动加载到CPU寄存器的内容 */
	pxTopOfStack--;
	*pxTopOfStack = portINITIAL_XPSR;
	pxTopOfStack --;
	*pxTopOfStack = ((StackType_t)pxCode) & portSTART_ADDRESS_MASK;
	pxTopOfStack--;
	*pxTopOfStack = (StackType_t)prvTaskExitError;
	pxTopOfStack -= 5; /* R12、R3、R2、R1默认初始化为0 */
	*pxTopOfStack = (StackType_t)pvParameters;
	
	/* 异常发生时，手动加载到CPU寄存器的内容 */
	pxTopOfStack -= 8;
	
	/* 返回栈顶指针，此时pxTopOfStack指向空栈 */
	return pxTopOfStack;
}

void vPortEnterCritical(void)
{
	portDISABLE_INTERRUPTS();
	uxCriticalNesting++;
	
	if(uxCriticalNesting == 1)
	{
//		configASSERT((portNVIC_INT_CTRL_REG & portVECTACTIVE_MASK) == 0);
	}
}

void vPortExitCritical(void)
{
//	configASSERT(uxCriticalNesting);
	uxCriticalNesting--;
	if(uxCriticalNesting == 0)
	{
		portENABLE_INTERRUPTS();
	}
}

/* SysTick中断服务函数 */
void xPortSysTickHandler(void)
{
	/* 关中断 */
	vPortRaiseBASEPRI();
	{
		/* 更新系统时基 */
		if(xTaskIncrementTick() != pdFALSE)
		{
			/* 任务切换，即触发PendSV */
			//portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT;
			taskYIELD();
		}
	}
	/* 开中断 */
	vPortClearBASEPRIFromISR();
}

