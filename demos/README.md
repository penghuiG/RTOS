# FreeRTOS Linux 学习环境

基于 **POSIX 模拟器** 在 Ubuntu Linux 上运行 FreeRTOS，无需真实硬件即可学习 FreeRTOS 的核心概念。

## 环境要求

- Ubuntu Linux (已在 24.04 测试)
- GCC 13.3+
- CMake 3.15+
- pthread 库

## 目录结构

```
freeRTOS/
├── FreeRTOS-Kernel-main/          # FreeRTOS 内核源码
│   ├── include/                   # 内核头文件
│   ├── portable/
│   │   └── ThirdParty/GCC/Posix/  # Linux POSIX 模拟器端口
│   └── ...
└── demos/
    ├── CMakeLists.txt             # 构建配置
    ├── README.md                  # 本文件
    ├── include/
    │   └── FreeRTOSConfig.h       # FreeRTOS 配置文件
    └── src/
        ├── common.h               # 共用回调函数
        ├── demo01_task_basics.c   # 任务基础
        ├── demo02_task_priority.c # 任务优先级
        ├── demo03_queue.c         # 队列通信
        ├── demo04_semaphore_mutex.c # 信号量与互斥量
        ├── demo05_software_timer.c  # 软件定时器
        ├── demo06_event_group.c   # 事件组
        ├── demo07_task_notification.c # 任务通知
        └── demo08_stream_buffer.c # 流缓冲区
```

## 快速开始

### 1. 构建所有 demo

```bash
cd demos
mkdir -p build && cd build
cmake ..
make -j$(nproc)
```

### 2. 运行 demo

```bash
# 运行任意一个 demo
./demo01_task_basics
./demo02_task_priority
./demo03_queue
./demo04_semaphore_mutex
./demo05_software_timer
./demo06_event_group
./demo07_task_notification
./demo08_stream_buffer
```

### 3. 使用 GDB 调试

```bash
gdb ./demo01_task_basics
(gdb) break vTask1_Function
(gdb) run
(gdb) next
```

## Demo 详细说明

### Demo 01: 基本任务创建与调度
**学习目标**: `xTaskCreate()`, `vTaskDelay()`, `vTaskDelayUntil()`, `vTaskDelete()`

- 创建多个任务，观察调度行为
- 对比 `vTaskDelay()` (相对延迟) 和 `vTaskDelayUntil()` (精确周期)
- 学习任务信息查询 API

### Demo 02: 任务优先级与抢占
**学习目标**: 优先级抢占调度、`vTaskPrioritySet()`, `uxTaskPriorityGet()`

- 观察高优先级任务如何抢占低优先级任务
- 动态修改任务优先级
- 理解调度策略

### Demo 03: 队列 (Queue) 通信
**学习目标**: `xQueueCreate()`, `xQueueSend()`, `xQueueReceive()`, `xQueuePeek()`

- 生产者-消费者模式
- `SendToBack` vs `SendToFront`
- `xQueuePeek()` 查看但不取出
- `xQueueReset()` 清空队列

### Demo 04: 信号量与互斥量
**学习目标**: 二值信号量、互斥量、计数信号量

- 二值信号量: 任务间事件同步
- 互斥量: 保护共享资源
- 计数信号量: 管理有限资源池

### Demo 05: 软件定时器
**学习目标**: `xTimerCreate()`, `xTimerStart()`, `xTimerStop()`, `xTimerReset()`

- 一次性定时器 (One-Shot)
- 自动重载定时器 (Auto-Reload)
- 定时器重置操作

### Demo 06: 事件组 (Event Groups)
**学习目标**: `xEventGroupCreate()`, `xEventGroupSetBits()`, `xEventGroupWaitBits()`, `xEventGroupSync()`

- 等待任意位 (OR) vs 等待所有位 (AND)
- 任务同步点 (Barrier Sync)

### Demo 07: 任务通知 (Task Notifications)
**学习目标**: `xTaskNotifyGive()`, `ulTaskNotifyTake()`, `xTaskNotify()`, `xTaskNotifyWait()`

- 轻量级信号量模式
- 位操作模式 (类似事件组)
- 数值传递模式
- 不同操作模式对比

### Demo 08: 流缓冲区与消息缓冲区
**学习目标**: `xStreamBufferCreate()`, `xStreamBufferSend()`, `xMessageBufferSend()`

- Stream Buffer: 原始字节流 (无消息边界)
- Message Buffer: 保留消息边界
- 适用场景: UART、TCP 等流式数据

## FreeRTOSConfig.h 配置说明

关键配置项:
| 配置项 | 值 | 说明 |
|--------|-----|------|
| `configTICK_RATE_HZ` | 100 | 系统节拍频率 (10ms) |
| `configMAX_PRIORITIES` | 10 | 最大优先级数 |
| `configTOTAL_HEAP_SIZE` | 256KB | 堆大小 |
| `configUSE_PREEMPTION` | 1 | 启用抢占式调度 |
| `configUSE_TIMERS` | 1 | 启用软件定时器 |
| `configCHECK_FOR_STACK_OVERFLOW` | 2 | 栈溢出检测 |

## 学习路线建议

1. **入门**: Demo01 (任务) → Demo02 (优先级)
2. **通信**: Demo03 (队列) → Demo04 (信号量)
3. **高级**: Demo05 (定时器) → Demo06 (事件组)
4. **进阶**: Demo07 (通知) → Demo08 (流缓冲区)

## 参考资料

- [FreeRTOS 官方文档](https://www.freertos.org/Documentation/RTOS_book.html)
- [FreeRTOS API 参考](https://www.freertos.org/a00113.html)
- [FreeRTOS POSIX 移植](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/main/portable/ThirdParty/GCC/Posix)