#include "task.h"
#include "port.h"

extern TCB_t Task1TCB;
extern TCB_t Task2TCB;
extern TCB_t IdleTaskTCB;
extern TaskHandle_t xIdleTaskHandle;
extern TickType_t xTickCount;

static volatile UBaseType_t uxCurrentNumberOfTasks  = ( UBaseType_t ) 0U;
static volatile UBaseType_t uxTopReadyPriority = tskIDLE_PRIORITY;
UBaseType_t uxCriticalNesting = 0;
TCB_t * volatile pxCurrentTCB;
List_t pxReadyTasksLists[configMAX_PRIORITIES];
static TickType_t xNextTaskUnblockTime;

static List_t xDelayedTaskList1;
static List_t xDelayedTaskList2;
static List_t * volatile pxDelayedTaskList;
static List_t * volatile pxOverflowDelayedTaskList;
static volatile UBaseType_t xNumOfOverflows = ( UBaseType_t ) 0U;

void vApplicationGetIdleTaskMemory(TCB_t **ppxIdleTaskTCBBuffer,
								   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize);
static portTASK_FUNCTION( prvIdleTask, pvParameters );
static void prvAddNewTaskToReadyList(TCB_t *pxNewTCB);

/* 查找最高优先级的就绪任务：通用方法 */
#if (configUSE_PORT_OPTIMISED_TASK_SELECTION == 0)
	/* uxTopReadyPriority 存的是就绪任务的最高优先级 */
	#define taskRECORD_READY_PRIORITY(uxPrioroty)\
	{\
		if((uxPriority) > uxTopReadyPriority)\
		{\
			uxTopReadyPriority = (uxPriority);\
		}\
	}    /* taskRECORD_READY_PRIORITY */
	
/*-----------------------------------------------------------------*/
	
	#define taskSELECT_HIGHEST_PRIORITY_TASK()\
	{\
		UBaseType_t uxTopPriority = uxTopReadyPriority;\
		/* 寻找包含就绪任务的最高优先级的队列 */\
		while(listLIST_IS_EMPTY(&(pxReadyTasksLists[uxTopPriority])))\
		{\
			--uxTopPriority;\
		}\
		/* 获取优先级最高的就绪任务的TCB，然后更新到pxCurrentTzCB */\
		listGET_OWNER_OF_NEXT_ENTRY(pxCurrentTCB, &(pxReadyTasksLists[uxTopPriority]));\
		/* 更新uxTopReadyPriority */\
		uxTopReadyPriority = uxTopPriority;\
	}    /* taskSELECT_HIGHEST_PRIORITY_TAXK */
	
/*-----------------------------------------------------------------*/
	
	#define taskRESET_READY_PRIORITY(uxPriority)
	#define portRESET_READY_PRIORITY(uxPriority, uxTopReadyPriority)
	
	/* 查找最高优先级的就绪任务：根据处理器架构优化后的方法 */
#else /* configUSE_PORT_OPTIMISED_TASK_SELECTION */
	#define taskRECORD_READY_PRIORITY(uxPriority)\
	        portRECORD_READY_PRIORITY(uxPriority, uxTopReadyPriority)
	
/*-----------------------------------------------------------------*/
	#define taskSELECT_HIGHEST_PRIORITY_TASK()\
	{\
		UBaseType_t uxTopPriority;\
		/* 寻找最高优先级*/\
		portGET_HIGHEST_PRIORITY(uxTopPriority, uxTopReadyPriority);\
		/* 获取优先级最高的就绪任务的TCB，然后更新到pxCurrentTCB */\
		listGET_OWNER_OF_NEXT_ENTRY(pxCurrentTCB, &(pxReadyTasksLists[uxTopPriority]));\
	}    /* taskSELECT_HIGHEST_PRIORITY_TASK() */

/*-----------------------------------------------------------------*/

	#if 1
		#define taskRESET_READY_PRIORITY(uxPriority)\
		{\
			if(listCURRENT_LIST_LENGTH(&(pxReadyTasksLists[(uxPriority)])) == (UBaseType_t)0)\
			{\
				portRESET_READY_PRIORITY((uxPriority), (uxTopReadyPriority));\
			}\
		}
	#else
		#define taskRESET_READY_PRIORITY(uxPriority)\
		{\
			portRESET_READY_PRIORITY((uxPriority), (uxTopReadyPriority));\
		}
	#endif
	
#endif    /* configUSE_PORT_OPTIMISED_TASK_SELECTION */

#define prvAddTaskToReadyList(pxTCB)\
		taskRECORD_READY_PRIORITY((pxTCB)->uxPriority);\
		vListInsertEnd(&(pxReadyTasksLists[(pxTCB)->uxPriority]), \
		               &((pxTCB)->xStateListItem));
#define taskSWITCH_DELAYED_LISTS()\
{\
	List_t *pxTemp;\
	pxTemp = pxDelayedTaskList;\
	pxDelayedTaskList = pxOverflowDelayedTaskList;\
	pxOverflowDelayedTaskList = pxTemp;\
	xNumOfOverflows++;\
	prvResetNextTaskUnblockTime();\
}

static void prvResetNextTaskUnblockTime(void)
{
	TCB_t *pxTCB;
	
	if(listLIST_IS_EMPTY(pxDelayedTaskList) != pdFALSE)
	{
		/* 当前延时列表为空，则设置xNextTaskUnblockTime等于最大值 */
		xNextTaskUnblockTime = portMAX_DELAY;
	}else
	{
		/* 当前列表不为空，则有任务在延时，则获取当前列表下第一个节点的排序值
		   然后将该节点的排序值更新到xNextTaskUnblockTime */
		(pxTCB) = (TCB_t *)listGET_OWNER_OF_HEAD_ENTRY(pxDelayedTaskList);
		xNextTaskUnblockTime = listGET_LIST_ITEM_VALUE(&((pxTCB)->xStateListItem));
	}
}
		
static void prvInitialiseNewTask(TaskFunction_t pxTaskCode,
	                             const char * const pcName,
								 const uint32_t ulStackDepth,
								 void * const pvParameters,
								 UBaseType_t uxPriority,
								 TaskHandle_t * const pxCreatedTask,
							     TCB_t *pxNewTCB)
{
	StackType_t *pxTopOfStack;
	UBaseType_t x;
	
	/* 获取栈顶地址 */
	pxTopOfStack = pxNewTCB->pxStack + (ulStackDepth - (uint32_t)1);
	/* 向下做8字节对齐 */
	pxTopOfStack = (StackType_t *)\
				   (((uint32_t)pxTopOfStack) & (~((uint32_t)0x0007)));
	
	/* 将任务的名字存储在TCB中 */
	for(x = (UBaseType_t)0; x < (UBaseType_t)configMAX_TASK_NAME_LEN; x++)
	{
		pxNewTCB->pcTaskName[x] = pcName[x];
		if(pcName[x] == 0x00)
		{
			break;
		}
	}
	/* 任务名字的长度不能超过configMAX_TASK_NAME_LEN */
	pxNewTCB->pcTaskName[configMAX_TASK_NAME_LEN - 1] = '\0';
	
	/* 初始化TCB中的xStateListItem节点 */
	vListInitialiseItem(&(pxNewTCB->xStateListItem));
	/* 设置xStateListItem节点的拥有者 */
	listSET_LIST_ITEM_OWNER(&(pxNewTCB->xStateListItem), pxNewTCB);
	
	/* 初始化优先级 */
	if(uxPriority >= (UBaseType_t)configMAX_PRIORITIES)
	{
		uxPriority = (UBaseType_t)configMAX_PRIORITIES - (UBaseType_t)1U;
	}
	pxNewTCB->uxPriority = uxPriority;
	
	/* 初始化任务栈 */
	pxNewTCB->pxTopOfStack = pxPortInitialiseStack(pxTopOfStack,
							 pxTaskCode,
							 pvParameters);
	
	/* 让任务句柄指向任务控制块 */
	if((void *)pxCreatedTask != NULL)
	{
		*pxCreatedTask = (TaskHandle_t)pxNewTCB;
	}
}

#if(configSUPPORT_STATIC_ALLOCATION == 1)

TaskHandle_t xTaskCreateStatic(TaskFunction_t pxTaskCode,
							   const char * const pcName,
							   const uint32_t ulStackDepth,
							   void * const pvParameters,
							   UBaseType_t uxPriority,
							   StackType_t * const puxStackBuffer,
							   TCB_t * const pxTaskBuffer)
{
	TCB_t *pxNewTCB;
	TaskHandle_t xReturn;
	
	if((pxTaskBuffer != NULL)&&(puxStackBuffer != NULL))
	{
		pxNewTCB = (TCB_t *)pxTaskBuffer;
		pxNewTCB->pxStack = (StackType_t *)puxStackBuffer;
		
		/* 创建新的任务 */
		prvInitialiseNewTask(pxTaskCode,		/* 任务入口 */
							 pcName,			/* 任务名称，字符串形式 */
							 ulStackDepth,		/* 任务栈大小，单位为字 */
							 pvParameters,		/* 任务形参 */
		                     uxPriority,		/* 优先级 */
							 &xReturn,			/* 任务句柄 */
							 pxNewTCB);			/* 任务栈起始地址 */
		/* 将任务添加到就绪列表 */
		prvAddNewTaskToReadyList(pxNewTCB);
	}else
	{
		xReturn = NULL;
	}
	
	/* 返回任务句柄，如果任务创建成功，此时xReturn应该指向任务控制块 */
	return xReturn;
}


#endif /*configSUPPORT_STATIC_ALLOCATION*/

/* 初始化任务相关的列表 */
void prvInitialiseTaskLists(void)
{
	UBaseType_t uxPriority;
	
	for(uxPriority = (UBaseType_t)0U; uxPriority < (UBaseType_t)configMAX_PRIORITIES; uxPriority++)
	{
		vListInitialise(&(pxReadyTasksLists[uxPriority]));
	}
	
	vListInitialise(&xDelayedTaskList1);
	vListInitialise(&xDelayedTaskList2);
	
	pxDelayedTaskList = &xDelayedTaskList1;
	pxOverflowDelayedTaskList = &xDelayedTaskList2;
}

void vTaskStartScheduler(void)
{
	/*=====================创建空闲任务start=====================*/
	TCB_t *pxIdleTaskTCBBuffer = NULL;		/* 用于指向空闲任务控制块 */
	StackType_t *pxIdleTaskStackBuffer = NULL; /* 用于空闲任务栈起始地址 */
	uint32_t ulIdleTaskStackSize;
	
	/* 获取空闲任务的内存：任务栈和任务TCB */
	vApplicationGetIdleTaskMemory(&pxIdleTaskTCBBuffer,
								  &pxIdleTaskStackBuffer,
	                              &ulIdleTaskStackSize);
	
	/* 创建空闲任务 */
	xIdleTaskHandle =
	xTaskCreateStatic((TaskFunction_t)prvIdleTask,          /* 任务入口 */
	                  (char *)"IDLE",                       /* 任务名称，字符串形式 */
                      (uint32_t)ulIdleTaskStackSize,        /* 任务栈大小，单体为字 */
					  (void *)NULL,			                /* 任务形参 */
					  (UBaseType_t) tskIDLE_PRIORITY,
				      (StackType_t *)pxIdleTaskStackBuffer, /* 任务栈起始地址 */
					  (TCB_t *)pxIdleTaskTCBBuffer );       /* 任务控制块 */ 

    /*=====================创建空闲任务end=====================*/
					  
	xNextTaskUnblockTime = portMAX_DELAY;
					  
	/* 启动调度器 */
	if(xPortStartScheduler() != pdFALSE)
	{
		/* 调度器启动成功，则不会返回，即不会来到这里 */
	}
}

static portTASK_FUNCTION( prvIdleTask, pvParameters )
{
	/* 防止编译器的警告 */
	( void ) pvParameters;
    
    for(;;)
    {
        /* 空闲任务暂时什么都不做 */
    }
}

#if 1
/* 任务切换，即寻找优先级最高的就绪任务 */
void vTaskSwitchContext(void)
{
	/* 获取优先级最高的就绪任务TCB，然后更新到pxCurrentTCB */
	taskSELECT_HIGHEST_PRIORITY_TASK();
}
#else
void vTaskSwitchContext(void)
{
	/* 如果当前任务是空闲任务，那么就去尝试执行任务1或者任务2， 
	   看看他们的延时时间是否结束，如果任务的延时时间均没有到期， 
	   那就返回继续执行空闲任务 */ 	
	if(pxCurrentTCB == &IdleTaskTCB)
	{
		if(Task1TCB.xTicksToDelay == 0)
		{
			pxCurrentTCB = &Task1TCB;
		}else if(Task2TCB.xTicksToDelay == 0)
		{
			pxCurrentTCB = &Task2TCB;
		}else
		{
			/* 任务延时均没有到期则返回，继续执行空闲任务 */
			return;
		}
	}else    /* 当前任务不是空闲任务则会执行到这里 */ 
	{
		/* 如果当前任务是任务1或者任务2的话，检查下另外一个任务, 
		   如果另外的任务不在延时中，就切换到该任务 
	       否则，判断下当前任务是否应该进入延时状态， 
	       如果是的话，就切换到空闲任务。否则就不进行任何切换 */ 		
		if(pxCurrentTCB == &Task1TCB)
		{
			if(Task2TCB.xTicksToDelay == 0)
			{
				pxCurrentTCB = &Task2TCB;
			}else if(pxCurrentTCB->xTicksToDelay != 0)
			{
				pxCurrentTCB = &IdleTaskTCB;
			}else
			{
				/* 返回，不进行切换，因为两个任务都处于延时中 */
				return;
			}
		}else if(pxCurrentTCB == &Task2TCB)
		{
			if(Task1TCB.xTicksToDelay == 0)
			{
				pxCurrentTCB = &Task1TCB;
			}else if(pxCurrentTCB->xTicksToDelay != 0)
			{
				pxCurrentTCB = &IdleTaskTCB;
			}else
			{
				/* 返回，不进行切换，因为两个任务都处于延时中 */
				return;
			}
		}
	}
}
#endif

static void prvAddCurrentTaskToDelayedList(TickType_t xTicksToWait)
{
	TickType_t xTimeToWake;
	
	/* 获取系统时期计数器xTickCount的值 */
	const TickType_t xConstTickCount = xTickCount;
	
	/* 将任务从就绪列表中移除 */
	if(uxListRemove(&(pxCurrentTCB->xStateListItem))
	   == (UBaseType_t)0)
	{
		/* 将任务在优先级位图中对应的位清除 */
		portRESET_READY_PRIORITY(pxCurrentTCB->uxPriority, 
								 uxTopReadyPriority);
	}
	
	/* 计算任务延时到期时，系统时基计数器xTiickCount的值是多少 */
	xTimeToWake = xConstTickCount + xTicksToWait;
	
	/* 将延时到期的值设置为节点的排序值 */
	listSET_LIST_ITEM_VALUE(&(pxCurrentTCB->xStateListItem), 
							xTimeToWake);
	
	/* 溢出 */
	if(xTimeToWake < xConstTickCount)
	{
		vListInsert(pxOverflowDelayedTaskList,
		            &(pxCurrentTCB->xStateListItem));
	}else     /* 没有溢出 */
	{
		vListInsert(pxDelayedTaskList,
					&(pxCurrentTCB->xStateListItem));
		/* 更新下一个任务解锁时刻变量xNextTaskUnblockTime的值 */
		if(xTimeToWake < xNextTaskUnblockTime)
		{
			xNextTaskUnblockTime = xTimeToWake;
		}
	}
}

void vTaskDelay(const TickType_t xTicksToDelay)
{
	TCB_t *pxTCB = NULL;
	
	/* 获取当前任务的TCB */
	pxTCB = pxCurrentTCB;
	
	/* 设置延时时间 */
	// pxTCB->xTicksToDelay = xTicksToDelay;
	
	/* 将任务插入到延时列表 */
	prvAddCurrentTaskToDelayedList(xTicksToDelay);
	
	/* 任务切换 */
	taskYIELD();
}



BaseType_t xTaskIncrementTick(void)
{
	TCB_t *pxTCB = NULL;
	TickType_t xItemValue;
	BaseType_t xSwitchRequired = pdFALSE;
	
	/* 更新系统时基计数器xTickCount，xTickCount是一个在port.c中定义的全局变量 */
	const TickType_t xConstTickCount = xTickCount + 1;
	xTickCount = xConstTickCount;
	
	/* 如果xConstTickCount溢出，则切换延时列表 */
	if(xConstTickCount == (TickType_t)0U)
	{
		taskSWITCH_DELAYED_LISTS();
	}
	
	/* 最近的延时任务延时到期 */
	if(xConstTickCount >= xNextTaskUnblockTime)
	{
		for(;;)
		{
			if(listLIST_IS_EMPTY(pxDelayedTaskList) != pdFALSE)
			{
				/* 延时列表为空，设置xNextTaskUnblockTime为可能的最大值 */
				xNextTaskUnblockTime = portMAX_DELAY;
				break;
			}else    /* 延时列表不为空 */
			{
				pxTCB = (TCB_t *)listGET_OWNER_OF_HEAD_ENTRY(pxDelayedTaskList);
				xItemValue = listGET_LIST_ITEM_VALUE(&(pxTCB->xStateListItem));
				
				/* 直到将延时列表中所有延时到期的任务移除才跳出for循环 */
				if(xConstTickCount < xItemValue)
				{
					xNextTaskUnblockTime = xItemValue;
					break;
				}
				
				/* 将任务从延时列表移除，消除等待状态 */
				(void)uxListRemove(&(pxTCB->xStateListItem));
				
				/* 将解除等待的任务添加到就绪列表 */
				prvAddTaskToReadyList(pxTCB);
				
				#if (configUSE_PREEMPTION == 1)
				{
					if(pxTCB->uxPriority >= pxCurrentTCB->uxPriority)
					{
						xSwitchRequired = pdTRUE;
					}
				}
				#endif /*  configUSE_PREEMPTION */
			}
		}
	}    /* xConstTickCount >= xNextTaskUnblockTime */ 
	
	#if ((configUSE_PREEMPTION == 1)&&(configUSE_TIME_SLICING == 1))
	{
		if(listCURRENT_LIST_LENGTH(&(pxReadyTasksLists[pxCurrentTCB->uxPriority]))
			                       > (UBaseType_t)1)
		{
			xSwitchRequired = pdTRUE;
		}
	}
	#endif /* ((configUSE_PREEMPTION = 1) && (configUSE_TIME_SLICING == 1)) */
	/* 任务切换 */
	//portYIELD();
	return xSwitchRequired;
}

/* 将任务添加到就绪列表 */
static void prvAddNewTaskToReadyList(TCB_t *pxNewTCB)
{
	/* 进入临界段 */
	taskENTER_CRITICAL();
	{
		/* 全局任务计时器加一操作 */
		uxCurrentNumberOfTasks++;
		
		/* 如果pxCurrentTCB为空，则将pxCurrentTCB指向新的任务 */
		if(pxCurrentTCB == NULL)
		{
			pxCurrentTCB = pxNewTCB;
			/* 如果是第一次创建任务，则需要初始化任务相关的列表 */
			if(uxCurrentNumberOfTasks == (UBaseType_t)1)
			{
				/* 初始化任务相关的列表 */
				prvInitialiseTaskLists();
			}
		}else /* 如果pxCurrentTCB不为空，则根据任务的优先级将pxCurrentTCB指向最高优先级任务的TCB */
		{
			if(pxCurrentTCB->uxPriority <= pxNewTCB->uxPriority)
			{
				pxCurrentTCB = pxNewTCB;
			}
		}
		/* 将任务添加到就绪列表 */
		prvAddTaskToReadyList(pxNewTCB);
	}
	/* 退出临界段 */
	taskEXIT_CRITICAL();
}
