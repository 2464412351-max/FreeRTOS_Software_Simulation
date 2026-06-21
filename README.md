# FreeRTOS 软件仿真实验

## 项目简介

本项目是《FreeRTOS 内核实现与应用开发实战》教程的第一个实验项目，基于 Keil MDK5 的软件仿真环境（Simulation），在无需实际硬件的情况下运行 FreeRTOS 内核，用于学习和理解 FreeRTOS 的任务调度机制。

## 工程信息

| 项目 | 内容 |
|------|------|
| **工程名称** | FreeRTOS Software Simulation |
| **教程章节** | 第 1 章 - 软件仿真入门 |
| **开发环境** | Keil MDK5 |
| **仿真芯片** | ARM Cortex-M3 |
| **FreeRTOS 版本** | 精简内核（学习版） |
| **内存管理** | 静态内存分配（Static Allocation） |

## 目录结构

```
01FreeRTOS_Software_Simulation/
├── Doc/                    # 文档目录
│   └── readme.txt          # 工程说明文件
├── Project/                # Keil 工程目录
│   ├── Fire_FreeRTOS.uvprojx  # Keil 工程文件（核心）
│   ├── Listings/           # 汇编列表文件（编译生成，不提交）
│   └── Objects/            # 目标文件/固件（编译生成，不提交）
├── User/                   # 用户代码目录
│   └── main.c              # 主程序（任务创建与调度）
├── freertos/               # FreeRTOS 内核源码
│   ├── list.c              # 双向链表实现
│   ├── task.c              # 任务管理实现
│   └── Source/
│       ├── include/        # FreeRTOS 头文件
│       │   ├── FreeRTOSConfig.h  # FreeRTOS 内核配置
│       │   ├── list.h
│       │   ├── port.h
│       │   ├── portmacro.h
│       │   ├── projdefs.h
│       │   └── task.h
│       └── portable/
│           └── RVDS/
│               └── ARM_CM3/
│                   └── port.c    # Cortex-M3 移植层代码
├── .gitignore              # Git 忽略规则
└── README.md               # 本文件（工程说明文档）
```

## 功能描述

### 核心功能

本项目在软件仿真环境中实现了 FreeRTOS 的基础任务调度，包含以下核心功能：

1. **静态任务创建**：使用 `xTaskCreateStatic()` 函数创建任务，任务控制块（TCB）和堆栈均由用户静态分配
2. **多任务并发**：创建了 3 个用户任务（Task1、Task2、Task3）
3. **任务优先级**：演示了不同优先级的任务调度行为
   - Task1：优先级 2
   - Task2：优先级 2
   - Task3：优先级 3
4. **空闲任务**：实现了 `vApplicationGetIdleTaskMemory()` 回调函数，为空闲任务提供静态内存
5. **任务标志位**：通过 `flag1`、`flag2`、`flag3` 全局变量观察任务的运行状态

### 任务代码分析

**Task1 / Task2**（优先级 2）：
- 通过 `flag1` / `flag2` 的置位和复位标志任务运行
- 使用软件延时 `delay()`（阻塞式延时，不会释放 CPU）
- 两个同优先级任务会被轮流调度执行

**Task3**（优先级 3）：
- 优先级最高，会抢占 Task1 和 Task2
- 使用 `vTaskDelay()` 阻塞延时（释放 CPU，让低优先级任务运行）

## FreeRTOS 配置要点

`FreeRTOSConfig.h` 中的关键配置：

```c
#define configMAX_PRIORITIES        // 最大优先级数
#define configMINIMAL_STACK_SIZE    // 空闲任务堆栈大小
#define configSUPPORT_STATIC_ALLOCATION 1  // 支持静态内存分配
```

## 编译与运行

### 软件仿真步骤

1. 打开 Keil MDK5
2. 打开工程文件 `Project/Fire_FreeRTOS.uvprojx`
3. 编译工程（快捷键 F7）
4. 进入软件仿真模式（快捷键 Ctrl+F5）
5. 运行程序（快捷键 F5）
6. 在观察窗口中查看 `flag1`、`flag2`、`flag3` 的变化

### 预期观察结果

- Task3 优先级最高，首先运行
- Task3 调用 `vTaskDelay()` 后，Task1 和 Task2 获得运行机会
- Task1 和 Task2 同优先级，轮流调度
- 通过 flag 变量的变化可以观察任务切换的时序

## 技术要点总结

| 知识点 | 说明 |
|--------|------|
| **静态内存分配** | TCB 和 Stack 由用户预先定义，不需要 heap |
| **任务优先级** | 数值越大优先级越高 |
| **任务调度器** | `vTaskStartScheduler()` 启动调度器后不会返回 |
| **阻塞式延时** | `vTaskDelay()` 会让任务进入阻塞态，释放 CPU |
| **空闲任务钩子** | 使用静态分配时必须实现 `vApplicationGetIdleTaskMemory()` |

## 学习要点

通过本工程应掌握：
1. FreeRTOS 任务的基本概念
2. 静态任务创建函数 `xTaskCreateStatic()` 的使用
3. 任务优先级对调度顺序的影响
4. `vTaskDelay()` 与软件延时 `delay()` 的区别
5. 双向链表在 FreeRTOS 中的应用（`pxReadyTasksLists[]`）

## 版本信息

- **创建日期**：2026-06-21
- **FreeRTOS 内核**：精简学习版
- **开发工具**：Keil MDK5
- **目标平台**：ARM Cortex-M3 软件仿真
