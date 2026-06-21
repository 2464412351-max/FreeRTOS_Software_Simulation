#ifndef  TASK_H
#define  TASK_H

#include "FreeRTOSconfig.h"
#include "portmacro.h"
#include "list.h"
#include "projdefs.h"
#include "port.h"

/* 任务切换宏 */
#define taskYIELD()  portYIELD()

/* 进入和退出临界段宏定义 */
#define taskENTER_CRITICAL() 				portENTER_CRITICAL()
#define taskENTER_CRITICAL_FROM_ISR() 		portSET_INTERRUPT_MASK_FROM_ISR()
#define taskEXIT_CRITICAL() 				portEXIT_CRITICAL()
#define taskEXIT_CRITICAL_FROM_ISR(x) 		portCLEAR_INTERRUPT_MASK_FROM_ISR(x)

/* 空闲任务优先级宏定义 */
#define tskIDLE_PRIORITY    ((UBaseType_t)0U)

typedef void * TaskHandle_t;

/* 任务控制块结构体定义 */
typedef struct tskTaskControlBlock
{
	volatile StackType_t *pxTopOfStack;            /* 栈顶 */
	ListItem_t           xStateListItem;           /* 任务节点 */
	StackType_t			 *pxStack;                 /* 任务栈起始地址 */
	char				 pcTaskName[configMAX_TASK_NAME_LEN]; /* 任务名称，字符串形式 */
	TickType_t 			 xTicksToDelay;                      /* 用于延时 */
	UBaseType_t			 uxPriority;				/* 优先级 */
} tskTCB;

typedef tskTCB TCB_t;

/* 外部变量声明 */
extern TCB_t * volatile pxCurrentTCB;
extern List_t pxReadyTasksLists[configMAX_PRIORITIES];

/* 函数声明 */
TaskHandle_t xTaskCreateStatic(TaskFunction_t pxTaskCode,
                              const char * const pcName,
                              const uint32_t ulStackDepth,
                              void * const pvParameters,
							  UBaseType_t uxPriority,
                              StackType_t * const puxStackBuffer,
                              TCB_t * const pxTaskBuffer);
void prvInitialiseTaskLists(void);
void vTaskStartScheduler(void);
void vTaskSwitchContext(void);
BaseType_t xTaskIncrementTick(void);
void vTaskDelay(const TickType_t xTicksToDelay);
							  
#endif
