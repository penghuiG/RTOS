/*
 * Demo 07 - 任务通知 (Task Notifications)
 *
 * 学习目标:
 *   1. 理解任务通知的轻量级特性 (比队列/信号量更快)
 *   2. 学习 xTaskNotify() / xTaskNotifyWait()
 *   3. 学习不同的通知值操作模式 (Set, Increment, Or, etc.)
 *   4. 了解任务通知的限制 (每个任务有通知数组)
 *
 * 运行方式:
 *   cd build && ./demo07_task_notification
 */

#include "FreeRTOS.h"
#include "task.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
/* 通知位定义 (用于位操作模式) */
#define NOTIFY_BIT_DATA_READY    ( 1 << 0 )
#define NOTIFY_BIT_ERROR         ( 1 << 1 )
#define NOTIFY_BIT_SHUTDOWN      ( 1 << 2 )

/*-----------------------------------------------------------*/
/*
 * 第一部分: 使用通知作为轻量级信号量
 * xTaskNotifyGive() / ulTaskNotifyTake() 类似二值/计数信号量
 */

static TaskHandle_t xReceiverHandle = NULL;

static void vNotifSenderTask( void * pvParameters )
{
    int i;
    ( void ) pvParameters;

    printf( "[Sender] 启动, 将发送 5 次通知\n" );

    for( i = 0; i < 5; i++ )
    {
        vTaskDelay( pdMS_TO_TICKS( 500 ) );

        printf( "[Sender] 发送通知 %d\n", i + 1 );

        /* 增量通知 - 类似计数信号量 */
        xTaskNotifyGive( xReceiverHandle );
    }

    printf( "[Sender] 发送完毕\n" );
    vTaskDelete( NULL );
}

static void vNotifReceiverTask( void * pvParameters )
{
    uint32_t ulNotificationValue;
    int count = 0;

    ( void ) pvParameters;

    printf( "[Receiver] 启动, 等待通知...\n" );

    for( ; ; )
    {
        /* 阻塞等待通知，清零方式获取 (类似信号量 Take) */
        ulNotificationValue = ulTaskNotifyTake(
            pdTRUE,                   /* pdTRUE = 清零, pdFALSE = 递减 */
            pdMS_TO_TICKS( 2000 )     /* 超时 */
        );

        if( ulNotificationValue > 0 )
        {
            count++;
            printf( "[Receiver] 收到通知 %d (值=%lu)\n",
                    count, ( unsigned long ) ulNotificationValue );
        }
        else
        {
            printf( "[Receiver] 超时, 共收到 %d 次通知\n", count );
            break;
        }
    }

    printf( "[Receiver] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 第二部分: 使用通知传递数据值
 * xTaskNotify() 不同操作模式
 */

static void vNotifValueSenderTask( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[ValueSender] 启动\n" );

    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    /* 模式 1: eSetBits - 设置位 (类似事件组) */
    printf( "[ValueSender] eSetBits: 设置 NOTIFY_BIT_DATA_READY\n" );
    xTaskNotify( xReceiverHandle, NOTIFY_BIT_DATA_READY, eSetBits );
    vTaskDelay( pdMS_TO_TICKS( 300 ) );

    /* 继续设置更多位 */
    printf( "[ValueSender] eSetBits: 设置 NOTIFY_BIT_ERROR\n" );
    xTaskNotify( xReceiverHandle, NOTIFY_BIT_ERROR, eSetBits );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    /* 设置关闭位 */
    printf( "[ValueSender] eSetBits: 设置 NOTIFY_BIT_SHUTDOWN\n" );
    xTaskNotify( xReceiverHandle, NOTIFY_BIT_SHUTDOWN, eSetBits );

    vTaskDelay( pdMS_TO_TICKS( 2000 ) );

    /* 模式 2: eSetValueWithOverwrite - 覆盖写入值 */
    printf( "[ValueSender] eSetValueWithOverwrite: 写入值 12345\n" );
    xTaskNotify( xReceiverHandle, 12345, eSetValueWithOverwrite );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    printf( "[ValueSender] eSetValueWithOverwrite: 写入值 67890 (覆盖)\n" );
    xTaskNotify( xReceiverHandle, 67890, eSetValueWithOverwrite );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    /* 模式 3: eNoAction - 仅唤醒任务 */
    printf( "[ValueSender] eNoAction: 仅唤醒任务\n" );
    xTaskNotify( xReceiverHandle, 0, eNoAction );

    printf( "[ValueSender] 任务完成\n" );
    vTaskDelete( NULL );
}

static void vNotifValueReceiverTask( void * pvParameters )
{
    uint32_t ulValue;
    BaseType_t xResult;

    ( void ) pvParameters;

    printf( "[ValueReceiver] 启动, 等待通知...\n" );

    /* 第一次: 等待位操作通知 */
    xResult = xTaskNotifyWait(
        0,                        /* 进入时清除的位 */
        NOTIFY_BIT_SHUTDOWN,      /* 退出时清除的位 */
        &ulValue,                 /* 通知值输出 */
        pdMS_TO_TICKS( 3000 )     /* 超时 */
    );

    if( xResult == pdTRUE )
    {
        printf( "[ValueReceiver] 收到位通知: 0x%lx\n", ( unsigned long ) ulValue );

        if( ulValue & NOTIFY_BIT_DATA_READY )
        {
            printf( "[ValueReceiver]   -> DATA_READY 位已设置\n" );
        }
        if( ulValue & NOTIFY_BIT_ERROR )
        {
            printf( "[ValueReceiver]   -> ERROR 位已设置\n" );
        }
        if( ulValue & NOTIFY_BIT_SHUTDOWN )
        {
            printf( "[ValueReceiver]   -> SHUTDOWN 位已设置\n" );
        }
    }

    /* 第二次: 等待数值通知 */
    xResult = xTaskNotifyWait(
        0,                        /* 进入时清除的位 */
        0xFFFFFFFF,               /* 退出时清除所有位 */
        &ulValue,
        pdMS_TO_TICKS( 3000 )
    );

    if( xResult == pdTRUE )
    {
        printf( "[ValueReceiver] 收到数值通知: %lu\n", ( unsigned long ) ulValue );
    }

    /* 第三次: 等待 eNoAction 唤醒 */
    xResult = xTaskNotifyWait(
        0, 0xFFFFFFFF, &ulValue, pdMS_TO_TICKS( 3000 ) );

    if( xResult == pdTRUE )
    {
        printf( "[ValueReceiver] 被 eNoAction 唤醒 (值=%lu)\n",
                ( unsigned long ) ulValue );
    }

    printf( "[ValueReceiver] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/* 阶段控制 */
static void vPhaseController( void * pvParameters )
{
    ( void ) pvParameters;

    /* 阶段 1: 轻量级信号量模式 */
    printf( "\n========================================\n" );
    printf( "阶段 1: 通知作为轻量级信号量\n" );
    printf( "========================================\n" );

    xTaskCreate( vNotifReceiverTask, "NotifRx", 1024, NULL, 3, &xReceiverHandle );
    vTaskDelay( pdMS_TO_TICKS( 100 ) ); /* 确保接收者已启动 */
    xTaskCreate( vNotifSenderTask, "NotifTx", 1024, NULL, 2, NULL );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    /* 阶段 2: 值传递模式 */
    printf( "\n========================================\n" );
    printf( "阶段 2: 通知传递数据值\n" );
    printf( "========================================\n" );

    xTaskCreate( vNotifValueReceiverTask, "ValRx", 1024, NULL, 3, &xReceiverHandle );
    vTaskDelay( pdMS_TO_TICKS( 100 ) );
    xTaskCreate( vNotifValueSenderTask, "ValTx", 1024, NULL, 2, NULL );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    printf( "\n=== 所有通知演示完成，停止调度器 ===\n" );
    vTaskEndScheduler();
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 07: 任务通知\n" );
    printf( "============================================\n\n" );

    printf( "任务通知特点:\n" );
    printf("  - 比队列/信号量更快速 (直接写入 TCB)\n" );
    printf( "  - 每个任务有一个通知数组 (本配置: %d 项)\n",
            configTASK_NOTIFICATION_ARRAY_ENTRIES );
    printf( "  - 可用作轻量级信号量、事件组或消息传递\n\n" );

    xTaskCreate( vPhaseController, "PhaseCtrl", 2048, NULL, 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */