/*
 * Demo 05 - 软件定时器 (Software Timer)
 *
 * 学习目标:
 *   1. 学习 xTimerCreate() 创建软件定时器
 *   2. 理解一次性定时器 (one-shot) 和周期定时器 (auto-reload)
 *   3. 学习定时器的启动、停止、重置操作
 *   4. 了解定时器回调函数的注意事项
 *
 * 运行方式:
 *   cd build && ./demo05_software_timer
 */

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
static TimerHandle_t xOneShotTimer = NULL;
static TimerHandle_t xAutoReloadTimer = NULL;
static TimerHandle_t xResettableTimer = NULL;

/*-----------------------------------------------------------*/
/*
 * 一次性定时器回调 - 只触发一次
 */
static void vOneShotTimerCallback( TimerHandle_t xTimer )
{
    static int callCount = 0;
    callCount++;

    printf( "[OneShot Timer] 触发! 第 %d 次 (tick=%lu)\n",
            callCount, ( unsigned long ) xTaskGetTickCount() );
    printf( "[OneShot Timer] 定时器 ID = %ld\n",
            ( long ) pvTimerGetTimerID( xTimer ) );
}

/*-----------------------------------------------------------*/
/*
 * 自动重载定时器回调 - 周期性触发
 */
static void vAutoReloadTimerCallback( TimerHandle_t xTimer )
{
    static int callCount = 0;
    callCount++;

    printf( "[AutoReload Timer] 触发! 第 %d 次 (tick=%lu)\n",
            callCount, ( unsigned long ) xTaskGetTickCount() );

    /* 5 次后停止此定时器 */
    if( callCount >= 5 )
    {
        printf( "[AutoReload Timer] 已触发 5 次, 停止定时器\n" );
        xTimerStop( xTimer, 0 );
    }
}

/*-----------------------------------------------------------*/
/*
 * 可重置定时器回调
 */
static void vResettableTimerCallback( TimerHandle_t xTimer )
{
    printf( "[Reset Timer] 触发! (tick=%lu) - 如果到达这里说明没有被重置\n",
            ( unsigned long ) xTaskGetTickCount() );
}

/*-----------------------------------------------------------*/
/*
 * 控制任务 - 演示定时器的各种操作
 */
static void vTimerControlTask( void * pvParameters )
{
    ( void ) pvParameters;

    /* 阶段 1: 启动一次性定时器 */
    printf( "\n========================================\n" );
    printf( "阶段 1: 一次性定时器 (1秒后触发)\n" );
    printf( "========================================\n" );

    /* 设置定时器 ID */
    vTimerSetTimerID( xOneShotTimer, ( void * ) 42 );

    if( xTimerStart( xOneShotTimer, pdMS_TO_TICKS( 100 ) ) != pdPASS )
    {
        printf( "错误: 无法启动一次性定时器!\n" );
    }

    vTaskDelay( pdMS_TO_TICKS( 2000 ) );

    /* 阶段 2: 启动自动重载定时器 */
    printf( "\n========================================\n" );
    printf( "阶段 2: 自动重载定时器 (500ms 周期)\n" );
    printf( "========================================\n" );

    if( xTimerStart( xAutoReloadTimer, pdMS_TO_TICKS( 100 ) ) != pdPASS )
    {
        printf( "错误: 无法启动自动重载定时器!\n" );
    }

    vTaskDelay( pdMS_TO_TICKS( 4000 ) );

    /* 阶段 3: 演示定时器重置 */
    printf( "\n========================================\n" );
    printf( "阶段 3: 定时器重置演示 (2秒超时)\n" );
    printf( "========================================\n" );

    xTimerStart( xResettableTimer, pdMS_TO_TICKS( 100 ) );

    printf( "[Control] 启动可重置定时器 (2秒后触发)\n" );

    vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    printf( "[Control] 1秒后重置定时器...\n" );
    xTimerReset( xResettableTimer, pdMS_TO_TICKS( 100 ) );

    vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    printf( "[Control] 再过 1 秒, 再次重置定时器...\n" );
    xTimerReset( xResettableTimer, pdMS_TO_TICKS( 100 ) );

    printf( "[Control] 等待定时器自然触发 (需要等待完整的 2 秒)\n" );
    vTaskDelay( pdMS_TO_TICKS( 3000 ) );

    xTimerStop( xResettableTimer, 0 );

    printf( "\n=== 所有定时器演示完成，停止调度器 ===\n" );
    vTaskEndScheduler();
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 05: 软件定时器\n" );
    printf( "============================================\n\n" );

    /*
     * 创建一次性定时器 (one-shot)
     * 周期: 1000ms, 只触发一次
     */
    xOneShotTimer = xTimerCreate(
        "OneShot",                    /* 名称 */
        pdMS_TO_TICKS( 1000 ),        /* 周期 */
        pdFALSE,                      /* pdFALSE = 一次性, pdTRUE = 自动重载 */
        ( void * ) 0,                 /* 定时器 ID */
        vOneShotTimerCallback         /* 回调函数 */
    );

    /*
     * 创建自动重载定时器 (auto-reload)
     * 周期: 500ms, 周期性触发
     */
    xAutoReloadTimer = xTimerCreate(
        "AutoReload",
        pdMS_TO_TICKS( 500 ),
        pdTRUE,                       /* pdTRUE = 自动重载 */
        ( void * ) 0,
        vAutoReloadTimerCallback
    );

    /*
     * 创建可重置定时器
     * 周期: 2000ms, 一次性但可被重置
     */
    xResettableTimer = xTimerCreate(
        "ResetTimer",
        pdMS_TO_TICKS( 2000 ),
        pdFALSE,
        ( void * ) 0,
        vResettableTimerCallback
    );

    if( ( xOneShotTimer == NULL ) || ( xAutoReloadTimer == NULL ) || ( xResettableTimer == NULL ) )
    {
        printf( "错误: 无法创建定时器!\n" );
        return 1;
    }

    printf( "定时器已创建:\n" );
    printf( "  - OneShot:   一次性, 1000ms\n" );
    printf( "  - AutoReload: 自动重载, 500ms\n" );
    printf( "  - ResetTimer: 可重置, 2000ms\n\n" );

    /* 创建控制任务 */
    xTaskCreate( vTimerControlTask, "TmrCtrl", 2048, NULL, 2, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */