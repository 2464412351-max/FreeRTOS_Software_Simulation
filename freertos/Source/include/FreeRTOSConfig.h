#ifndef  FREERTOSCONFIG_H
#define  FREERTOSCONFIG_H

/* 断言 */
#define vAssertCalled(char,int) printf("Error:%s,%d\r\n",char,int) 
#define configASSERT(x) if((x)==0) vAssertCalled(__FILE__,__LINE__) 

#define configUSE_16_BIT_TICKS		0
#define configSUPPORT_STATIC_ALLOCATION 1
#define configMAX_PRIORITIES 5
#define configMAX_TASK_NAME_LEN 16
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 191
#define configKERNEL_INTERRUPT_PRIORITY 255
#define configCPU_CLOCK_HZ    ((unsigned long)25000000)
#define configTICK_RATE_HZ    ((TickType_t)100)	

/* 修改FreeRos中SVC、PendSV 和SysTick中断服务函数的名称 */
#define xPortPendSVHandler PendSV_Handler
#define xPortSysTickHandler SysTick_Handler
#define vPortSVCHandler SVC_Handler

#define configMINIMAL_STACK_SIZE    ((unsigned short) 128)
	
#endif
