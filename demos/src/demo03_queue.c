/*
 * Demo 03 - 队列 (Queue) 通信
 *
 * 学习目标:
 *   1. 学习 xQueueCreate() 创建队列
 *   2. 学习 xQueueSend() / xQueueReceive() 发送和接收数据
 *   3. 理解生产者-消费者模式
 *   4. 学习 xQueueSendToFront() / xQueueSendToBack()
 *   5. 学习 xQueuePeek() 查看队列头部数据
 *
 * 运行方式:
 *   cd build && ./demo03_queue
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
/* 队列长度 */
#define QUEUE_LENGTH        5
#define ITEM_SIZE           sizeof( int32_t )

/*-----------------------------------------------------------*/
/* 队列句柄 */
static QueueHandle_t xQueue = NULL;

/*-----------------------------------------------------------*/
/*
 * 生产者任务 - 向队列发送数据
 */
static void vProducerTask( void * pvParameters )
{
    int32_t lValueToSend;
    int i;
    BaseType_t xStatus;

    ( void ) pvParameters;

    printf( "[Producer] 启动, 开始向队列发送数据...\n" );

    for( i = 0; i < 10; i++ )
    {
        lValueToSend = ( int32_t ) ( i + 1 ) * 100;

        /* 偶数发送到队列尾部，奇数发送到队列头部 */
        if( i % 2 == 0 )
        {
            xStatus = xQueueSendToBack( xQueue, &lValueToSend, pdMS_TO_TICKS( 100 ) );
            printf( "[Producer] 发送到队列尾部: %ld (状态=%s)\n",
                    ( long ) lValueToSend,
                    ( xStatus == pdPASS ) ? "成功" : "失败" );
        }
        else
        {
            xStatus = xQueueSendToFront( xQueue, &lValueToSend, pdMS_TO_TICKS( 100 ) );
            printf( "[Producer] 发送到队列头部: %ld (状态=%s)\n",
                    ( long ) lValueToSend,
                    ( xStatus == pdPASS ) ? "成功" : "失败" );
        }

        printf( "[Producer] 队列当前消息数: %lu\n",
                ( unsigned long ) uxQueueMessagesWaiting( xQueue ) );

        vTaskDelay( pdMS_TO_TICKS( 200 ) );
    }

    printf( "[Producer] 所有数据发送完毕\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 消费者任务 - 从队列接收数据
 */
static void vConsumerTask( void * pvParameters )
{
    int32_t lReceivedValue;
    BaseType_t xStatus;
    int count = 0;

    ( void ) pvParameters;

    printf( "[Consumer] 启动, 等待从队列接收数据...\n" );

    for( ; ; )
    {
        /* 尝试接收数据，超时 500ms */
        xStatus = xQueueReceive( xQueue, &lReceivedValue, pdMS_TO_TICKS( 500 ) );

        if( xStatus == pdPASS )
        {
            count++;
            printf( "[Consumer] 收到第 %d 条消息: %ld\n",
                    count, ( long ) lReceivedValue );

            /* 模拟处理时间 */
            vTaskDelay( pdMS_TO_TICKS( 150 ) );
        }
        else
        {
            printf( "[Consumer] 超时，没有更多数据 (共收到 %d 条)\n", count );
            break;
        }
    }

    printf( "[Consumer] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 演示 xQueuePeek() - 查看但不取出队列头部数据
 */
static void vPeekDemoTask( void * pvParameters )
{
    int32_t lPeekedValue;
    int32_t lSendValue = 999;
    BaseType_t xStatus;

    ( void ) pvParameters;

    printf( "\n[PeekDemo] === 演示 xQueuePeek() ===\n" );

    /* 先等待 Producer 和 Consumer 完成 */
    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    /* 发送一个数据到队列 */
    xQueueSend( xQueue, &lSendValue, pdMS_TO_TICKS( 100 ) );
    printf( "[PeekDemo] 发送数据: %ld\n", ( long ) lSendValue );

    /* 使用 Peek 查看 (不取出) */
    xStatus = xQueuePeek( xQueue, &lPeekedValue, pdMS_TO_TICKS( 100 ) );
    if( xStatus == pdPASS )
    {
        printf( "[PeekDemo] Peek 结果: %ld (数据仍在队列中)\n", ( long ) lPeekedValue );
        printf( "[PeekDemo] 队列消息数: %lu\n",
                ( unsigned long ) uxQueueMessagesWaiting( xQueue ) );
    }

    /* 再次 Peek 确认数据仍在 */
    xStatus = xQueuePeek( xQueue, &lPeekedValue, pdMS_TO_TICKS( 100 ) );
    if( xStatus == pdPASS )
    {
        printf( "[PeekDemo] 再次 Peek: %ld (确认数据未被取出)\n", ( long ) lPeekedValue );
    }

    /* 现在用 Receive 取出 */
    xQueueReceive( xQueue, &lPeekedValue, pdMS_TO_TICKS( 100 ) );
    printf( "[PeekDemo] Receive 取出: %ld\n", ( long ) lPeekedValue );
    printf( "[PeekDemo] 队列消息数: %lu\n",
            ( unsigned long ) uxQueueMessagesWaiting( xQueue ) );

    /* 清空队列 */
    xQueueReset( xQueue );
    printf( "[PeekDemo] 队列已重置, 消息数: %lu\n",
            ( unsigned long ) uxQueueMessagesWaiting( xQueue ) );

    printf( "[PeekDemo] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
static void vWatchdogTask( void * pvParameters )
{
    ( void ) pvParameters;

    for( ; ; )
    {
        vTaskDelay( pdMS_TO_TICKS( 1000 ) );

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
    printf( "FreeRTOS Demo 03: 队列 (Queue) 通信\n" );
    printf( "============================================\n\n" );

    /* 创建队列 */
    xQueue = xQueueCreate( QUEUE_LENGTH, ITEM_SIZE );

    if( xQueue == NULL )
    {
        printf( "错误: 无法创建队列!\n" );
        return 1;
    }

    printf( "队列已创建: 长度=%d, 每项大小=%lu 字节\n\n", QUEUE_LENGTH, ( unsigned long ) ITEM_SIZE );

    /* 创建生产者任务 */
    xTaskCreate( vProducerTask, "Producer", 2048, NULL, 2, NULL );

    /* 创建消费者任务 (更高优先级，优先处理) */
    xTaskCreate( vConsumerTask, "Consumer", 2048, NULL, 3, NULL );

    /* 创建 Peek 演示任务 */
    xTaskCreate( vPeekDemoTask, "PeekDemo", 2048, NULL, 1, NULL );

    /* 创建看门狗任务 */
    xTaskCreate( vWatchdogTask, "Watchdog", 1024, NULL,
                 tskIDLE_PRIORITY + 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */