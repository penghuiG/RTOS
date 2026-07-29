/*
 * Demo 02 - 任务优先级与抢占
 *
 * 学习目标:
 *   1. 理解 FreeRTOS 优先级抢占式调度
 *   2. 学习 uxTaskPriorityGet() 和 vTaskPrioritySet()
 *   3. 观察高优先级任务如何抢占低优先级任务
 *   4. 理解同优先级任务的时间片轮转调度
 *
 * 运行方式:
 *   cd build && ./demo02_task_priority
 */

#include "FreeRTOS.h"
#include "task.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
/* 优先级定义 */
#define HIGH_PRIORITY       3
#define MEDIUM_PRIORITY     2
#define LOW_PRIORITY        1

/*-----------------------------------------------------------*/
/*
 * 低优先级任务 - 模拟一个长时间运行的任务
 * 当高优先级任务就绪时，此任务会被抢占
 */
static void vLowPriorityTask( void * pvParameters )
{
    int i;
    TickType_t xStartTime;

    ( void ) pvParameters;
    xStartTime = xTaskGetTickCount();

    printf( "[LowPri] 开始运行 (优先级=%d)\n", LOW_PRIORITY );

    for( i = 0; i < 3; i++ )
    {
        printf( "[LowPri] 第 %d 轮开始 (tick=%lu)\n",
                i + 1, ( unsigned long ) ( xTaskGetTickCount() - xStartTime ) );

        /* 模拟一个 CPU 密集型工作 (不释放 CPU) */
        volatile unsigned long counter = 0;
        while( counter < 50000000UL )
        {
            counter++;
        }

        printf( "[LowPri] 第 %d 轮完成 (tick=%lu)\n",
                i + 1, ( unsigned long ) ( xTaskGetTickCount() - xStartTime ) );
    }

    printf( "[LowPri] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 高优先级任务 - 运行一段时间后删除自己
 * 演示抢占行为: 当此任务就绪时，会立即抢占低优先级任务
 */
static void vHighPriorityTask( void * pvParameters )
{
    TickType_t xStartTime;

    ( void ) pvParameters;
    xStartTime = xTaskGetTickCount();

    printf( "\n[HighPri] >>> 被唤醒! (优先级=%d, tick=%lu) <<<\n",
            HIGH_PRIORITY,
            ( unsigned long ) ( xTaskGetTickCount() - xStartTime ) );

    printf( "[HighPri] 正在执行高优先级工作...\n" );

    /* 做一些工作 */
    volatile unsigned long counter = 0;
    while( counter < 30000000UL )
    {
        counter++;
    }

    printf( "[HighPri] 工作完成，删除自身 (tick=%lu)\n",
            ( unsigned long ) ( xTaskGetTickCount() - xStartTime ) );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 动态优先级修改任务
 * 演示如何在运行时修改任务优先级
 */
static void vPriorityChangeTask( void * pvParameters )
{
    TaskHandle_t xLowPriHandle = ( TaskHandle_t ) pvParameters;

    printf( "[PriorityChanger] 启动 (优先级=%d)\n", MEDIUM_PRIORITY );

    /* 等待一段时间 */
    vTaskDelay( pdMS_TO_TICKS( 1000 ) );

    printf( "\n[PriorityChanger] 查询 LowPri 任务当前优先级...\n" );
    UBaseType_t uxCurrentPriority = uxTaskPriorityGet( xLowPriHandle );
    printf( "[PriorityChanger] LowPri 当前优先级 = %lu\n",
            ( unsigned long ) uxCurrentPriority );

    printf( "[PriorityChanger] 提升 LowPri 任务优先级到 %d!\n", HIGH_PRIORITY + 1 );
    vTaskPrioritySet( xLowPriHandle, HIGH_PRIORITY + 1 );

    uxCurrentPriority = uxTaskPriorityGet( xLowPriHandle );
    printf( "[PriorityChanger] LowPri 新优先级 = %lu\n",
            ( unsigned long ) uxCurrentPriority );

    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    printf( "[PriorityChanger] 恢复 LowPri 任务优先级到 %d\n", LOW_PRIORITY );
    vTaskPrioritySet( xLowPriHandle, LOW_PRIORITY );

    vTaskDelay( pdMS_TO_TICKS( 2000 ) );

    printf( "[PriorityChanger] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
static void vWatchdogTask( void * pvParameters )
{
    ( void ) pvParameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( 500 ) );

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
    TaskHandle_t xLowPriHandle = NULL;

    printf( "============================================\n" );
    printf( "FreeRTOS Demo 02: 任务优先级与抢占\n" );
    printf( "============================================\n\n" );
    printf( "调度策略: 优先级抢占式 + 同优先级时间片轮转\n\n" );

    /* 创建低优先级任务 */
    xTaskCreate( vLowPriorityTask, "LowPri", 1024, NULL,
                 LOW_PRIORITY, &xLowPriHandle );

    /* 创建高优先级任务 (延迟 500ms 后唤醒) */
    xTaskCreate( vHighPriorityTask, "HighPri", 1024, NULL,
                 HIGH_PRIORITY, NULL );

    /* 创建优先级修改任务 */
    xTaskCreate( vPriorityChangeTask, "PriChange", 1024,
                 ( void * ) xLowPriHandle, MEDIUM_PRIORITY, NULL );

    /* 创建看门狗任务 */
    xTaskCreate( vWatchdogTask, "Watchdog", 1024, NULL,
                 tskIDLE_PRIORITY + 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */