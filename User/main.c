/*
***************************************************
					包含的头文件
***************************************************
*/
#include "list.h"
#include "task.h"
#include "FreeRTOSConfig.h"

/*
***************************************************
					全局变量
***************************************************
*/
portCHAR flag1;
portCHAR flag2;
portCHAR flag3;

extern List_t pxReadyTasksLists[configMAX_PRIORITIES];

/*
***************************************************
					任务控制块 & STACK
***************************************************
*/
/* 定义空闲任务的栈 */
TaskHandle_t xIdleTaskHandle;
StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];
/* 定义空闲任务的任务控制块 */
TCB_t IdleTaskTCB;

TaskHandle_t Task1_Handle;
#define TASK1_STACK_SIZE		128
StackType_t Task1Stack[TASK1_STACK_SIZE];
TCB_t Task1TCB;

TaskHandle_t Task2_Handle;
#define TASK2_STACK_SIZE		128
StackType_t Task2Stack[TASK2_STACK_SIZE];
TCB_t Task2TCB;

TaskHandle_t Task3_Handle;
#define TASK3_STACK_SIZE		128
StackType_t Task3Stack[TASK2_STACK_SIZE];
TCB_t Task3TCB;

/*
***************************************************
					函数声明
***************************************************
*/
void delay(uint32_t count);
void Task1_Entry(void *p_arg);
void Task2_Entry(void *p_arg);
void Task3_Entry(void *p_arg);

/*
***************************************************
					mian函数
***************************************************
*/
int main(void)
{
	/* 硬件初始化 */
	/* 将硬件相关的初始化放在这里，如果是软件仿真则没有相关初始化代码 */
		
	/* 创建任务 */
	Task1_Handle = 
	xTaskCreateStatic((TaskFunction_t)Task1_Entry,		/* 任务入口 */
					  (char *)"Task1",					/* 任务名称，字符串形式 */
					  (uint32_t)TASK1_STACK_SIZE,		/* 任务栈大小，单位为字 */
					  (void *)NULL,						/* 任务形参 */
					  (UBaseType_t)2,					/* 任务优先级 */
					  (StackType_t *)Task1Stack,		/* 任务栈起始地址 */
					  (TCB_t *)&Task1TCB);				/* 任务控制块 */

	Task2_Handle = 
	xTaskCreateStatic((TaskFunction_t)Task2_Entry,		/* 任务入口 */
					  (char *)"Task2",					/* 任务名称，字符串形式 */
					  (uint32_t)TASK2_STACK_SIZE,		/* 任务栈大小，单位为字 */
					  (void *)NULL,						/* 任务形参 */
					  (UBaseType_t)2,					/* 任务优先级 */
					  (StackType_t *)Task2Stack,		/* 任务栈起始地址 */
					  (TCB_t *)&Task2TCB);				/* 任务控制块 */

	Task3_Handle = 
	xTaskCreateStatic((TaskFunction_t)Task3_Entry,		/* 任务入口 */
					  (char *)"Task3",					/* 任务名称，字符串形式 */
					  (uint32_t)TASK3_STACK_SIZE,		/* 任务栈大小，单位为字 */
					  (void *)NULL,						/* 任务形参 */
					  (UBaseType_t)3,					/* 任务优先级 */
					  (StackType_t *)Task3Stack,		/* 任务栈起始地址 */
					  (TCB_t *)&Task3TCB);				/* 任务控制块 */
	
	portDISABLE_INTERRUPTS();
					  
	/* 启动调度器，开始多任务调试，启动成功则不返回 */
	vTaskStartScheduler();
					  
	for(;;)
	{
		
	}
}

/*
***************************************************
					函数实现
***************************************************
*/
/* 软件延时 */
void delay(uint32_t count)
{
	for(; count != 0; count--);
}	
/* 任务1 */
void Task1_Entry(void *p_arg)
{
	for(;;)
	{
		flag1 = 1;
		//vTaskDelay(2);
		delay(100);
		flag1 = 0;
		delay(100);
		//vTaskDelay(2);
	}
}	

/* 任务2 */
void Task2_Entry(void *p_arg)
{
	for(;;)
	{
		flag2 = 1;
		//vTaskDelay(2);
		delay(100);
		flag2 = 0;
		delay(100);
		//vTaskDelay(2);
	}
}

/* 任务3 */
void Task3_Entry(void *p_arg)
{
	for(;;)
	{
		flag3 = 1;
		vTaskDelay(1);
//		delay(100);
		flag3 = 0;
//		delay(100);
		vTaskDelay(1);
	}
}


void vApplicationGetIdleTaskMemory(TCB_t **ppxIdleTaskTCBBuffer,
								   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCBBuffer = &IdleTaskTCB; 
    *ppxIdleTaskStackBuffer = IdleTaskStack; 
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE; 	
}
