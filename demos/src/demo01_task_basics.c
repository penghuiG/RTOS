/*
 * Demo 01 - 基本任务创建与调度
 *
 * 学习目标:
 *   1. 了解 FreeRTOS 任务的基本概念
 *   2. 学习 xTaskCreate() 创建任务
 *   3. 学习 vTaskDelay() 和 vTaskDelayUntil() 的区别
 *   4. 理解任务的生命周期 (创建 -> 运行 -> 删除)
 *
 * 运行方式:
 *   cd build && ./demo01_task_basics
 */

#include "FreeRTOS.h"
#include "task.h"
#include "common.h"
#include <stdio.h>
#include <stdlib.h>

/*-----------------------------------------------------------*/
/* 任务参数 */
#define TASK1_STACK_SIZE    1024
#define TASK2_STACK_SIZE    1024
#define TASK3_STACK_SIZE    1024

#define TASK1_PRIORITY      2
#define TASK2_PRIORITY      3
#define TASK3_PRIORITY      1   /* 最低优先级 */

/*-----------------------------------------------------------*/
/* 任务句柄 */
static TaskHandle_t xTask1Handle = NULL;
static TaskHandle_t xTask2Handle = NULL;
static TaskHandle_t xTask3Handle = NULL;

/*-----------------------------------------------------------*/
/*
 * 任务 1: 使用 vTaskDelay() 周期性运行
 * vTaskDelay() 是相对于调用时刻的延迟
 */
static void vTask1_Function( void * pvParameters )
{
    int count = 0;

    ( void ) pvParameters;

    printf( "[Task1] 启动 (优先级 %d) - 使用 vTaskDelay()\n", TASK1_PRIORITY );

    for( count = 0; count < 5; count++ )
    {
        printf( "[Task1] 第 %d 次执行, 当前 tick = %lu\n",
                count + 1, ( unsigned long ) xTaskGetTickCount() );

        /* vTaskDelay(): 从当前时刻开始延迟 500 个 tick (5秒) */
        vTaskDelay( pdMS_TO_TICKS( 500 ) );
    }

    printf( "[Task1] 完成所有工作, 删除自身\n" );
    vTaskDelete( NULL ); /* 删除自身 */
}

/*-----------------------------------------------------------*/
/*
 * 任务 2: 使用 vTaskDelayUntil() 精确周期运行
 * vTaskDelayUntil() 是固定周期，不受任务执行时间影响
 */
static void vTask2_Function( void * pvParameters )
{
    TickType_t xLastWakeTime;
    const TickType_t xPeriod = pdMS_TO_TICKS( 300 );
    int count = 0;

    ( void ) pvParameters;

    printf( "[Task2] 启动 (优先级 %d) - 使用 vTaskDelayUntil()\n", TASK2_PRIORITY );

    /* 获取当前 tick 值作为基准 */
    xLastWakeTime = xTaskGetTickCount();

    for( count = 0; count < 8; count++ )
    {
        printf( "[Task2] 第 %d 次执行, 当前 tick = %lu\n",
                count + 1, ( unsigned long ) xTaskGetTickCount() );

        /* vTaskDelayUntil(): 固定周期延迟，从 xLastWakeTime 开始计算 */
        vTaskDelayUntil( &xLastWakeTime, xPeriod );
    }

    printf( "[Task2] 完成所有工作, 删除自身\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 任务 3: 演示任务信息查询
 */
static void vTask3_Function( void * pvParameters )
{
    TaskStatus_t xTaskDetails;
    int count = 0;

    ( void ) pvParameters;

    printf( "[Task3] 启动 (优先级 %d) - 任务信息查询\n", TASK3_PRIORITY );

    for( count = 0; count < 6; count++ )
    {
        /* 查询 Task2 的状态信息 */
        if( xTask2Handle != NULL )
        {
            vTaskGetInfo( xTask2Handle, &xTaskDetails, pdTRUE, eInvalid );

            printf( "[Task3] Task2 状态: 名称=%s, 优先级=%lu, 状态=%d, 剩余栈=%lu\n",
                    xTaskDetails.pcTaskName,
                    ( unsigned long ) xTaskDetails.uxCurrentPriority,
                    ( int ) xTaskDetails.eCurrentState,
                    ( unsigned long ) xTaskDetails.usStackHighWaterMark );
        }

        printf( "[Task3] 当前任务数量: %lu\n",
                ( unsigned long ) uxTaskGetNumberOfTasks() );

        vTaskDelay( pdMS_TO_TICKS( 400 ) );
    }

    printf( "[Task3] 完成所有工作, 删除自身\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 当所有应用任务都删除后，空闲任务会继续运行。
 * 这里我们用一个"看门狗"任务来最终停止调度器。
 */
static void vWatchdogTask( void * pvParameters )
{
    ( void ) pvParameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( 500 ) );

        /* 如果只剩看门狗和空闲任务了，说明所有 demo 任务已完成 */
        if( uxTaskGetNumberOfTasks() <= 2 )
        {
            printf( "\n=== 所有 demo 任务已完成，停止调度器 ===\n" );
            vTaskEndScheduler();
            break;
        }
    }
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 01: 基本任务创建与调度\n" );
    printf( "============================================\n\n" );

    /* 创建任务 1 */
    xTaskCreate(
        vTask1_Function,       /* 任务函数 */
        "Task1",               /* 任务名称 */
        TASK1_STACK_SIZE,      /* 栈大小 (words) */
        NULL,                  /* 参数 */
        TASK1_PRIORITY,        /* 优先级 */
        &xTask1Handle          /* 任务句柄 */
    );

    /* 创建任务 2 */
    xTaskCreate(
        vTask2_Function,
        "Task2",
        TASK2_STACK_SIZE,
        NULL,
        TASK2_PRIORITY,
        &xTask2Handle
    );

    /* 创建任务 3 */
    xTaskCreate(
        vTask3_Function,
        "Task3",
        TASK3_STACK_SIZE,
        NULL,
        TASK3_PRIORITY,
        &xTask3Handle
    );

    /* 创建看门狗任务 (最低优先级) */
    xTaskCreate(
        vWatchdogTask,
        "Watchdog",
        1024,
        NULL,
        tskIDLE_PRIORITY + 1,
        NULL
    );

    /* 启动调度器 - 不会返回 */
    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    /* 如果执行到这里，说明内存不足无法创建空闲任务 */
    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */
