/*
 * Demo 08 - 流缓冲区 (Stream Buffer)
 *
 * 学习目标:
 *   1. 学习 xStreamBufferCreate() 创建流缓冲区
 *   2. 理解 Stream Buffer 与 Queue 的区别
 *   3. 学习 xStreamBufferSend() / xStreamBufferReceive()
 *   4. 了解 Message Buffer (消息缓冲区) 的用法
 *   5. 适用于流式数据传输场景 (如 UART、TCP)
 *
 * 运行方式:
 *   cd build && ./demo08_stream_buffer
 */

#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"
#include "message_buffer.h"
#include "common.h"
#include <stdio.h>
#include <string.h>

/*-----------------------------------------------------------*/
#define STREAM_BUFFER_SIZE      256
#define TRIGGER_LEVEL           1

/*-----------------------------------------------------------*/
static StreamBufferHandle_t xStreamBuffer = NULL;
static MessageBufferHandle_t xMessageBuffer = NULL;

/*-----------------------------------------------------------*/
/*
 * 第一部分: 流缓冲区 (Stream Buffer)
 * 原始字节流，无消息边界
 */

/* 生产者: 模拟传感器数据流 */
static void vStreamProducer( void * pvParameters )
{
    const char * pcData[] = {
        "Hello",
        " FreeRTOS",
        " Stream",
        " Buffer!",
        "DONE"
    };
    int i;
    size_t xBytesSent;

    ( void ) pvParameters;

    printf( "[StreamProducer] 启动\n" );

    for( i = 0; i < 5; i++ )
    {
        vTaskDelay( pdMS_TO_TICKS( 500 ) );

        xBytesSent = xStreamBufferSend(
            xStreamBuffer,
            pcData[ i ],
            strlen( pcData[ i ] ),
            pdMS_TO_TICKS( 200 )
        );

        printf( "[StreamProducer] 发送: \"%s\" (%lu 字节)\n",
                pcData[ i ], ( unsigned long ) xBytesSent );
    }

    printf( "[StreamProducer] 发送完毕\n" );
    vTaskDelete( NULL );
}

/* 消费者: 读取字节流 */
static void vStreamConsumer( void * pvParameters )
{
    char pcBuffer[ 64 ];
    size_t xReceivedBytes;
    int totalReceived = 0;

    ( void ) pvParameters;

    printf( "[StreamConsumer] 启动\n" );

    for( ; ; )
    {
        xReceivedBytes = xStreamBufferReceive(
            xStreamBuffer,
            pcBuffer,
            sizeof( pcBuffer ) - 1,
            pdMS_TO_TICKS( 2000 )
        );

        if( xReceivedBytes > 0 )
        {
            pcBuffer[ xReceivedBytes ] = '\0';
            totalReceived += xReceivedBytes;
            printf( "[StreamConsumer] 收到: \"%s\" (%lu 字节, 累计 %d)\n",
                    pcBuffer, ( unsigned long ) xReceivedBytes, totalReceived );

            /* 检查是否收到结束标记 */
            if( strstr( pcBuffer, "DONE" ) != NULL )
            {
                printf( "[StreamConsumer] 收到 DONE 标记\n" );
                break;
            }
        }
        else
        {
            printf( "[StreamConsumer] 超时\n" );
            break;
        }
    }

    printf( "[StreamConsumer] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 第二部分: 消息缓冲区 (Message Buffer)
 * 保留消息边界，每条消息有长度前缀
 */

/* 消息生产者 */
static void vMessageProducer( void * pvParameters )
{
    const char * pcMessages[] = {
        "Message 1: 系统启动",
        "Msg 2: 温度=25.5°C",
        "Msg 3: 湿度=60%",
        "Message 4: 状态正常",
        "Msg 5: 结束"
    };
    size_t xBytesSent;
    int i;

    ( void ) pvParameters;

    printf( "\n[MsgProducer] 启动\n" );

    for( i = 0; i < 5; i++ )
    {
        vTaskDelay( pdMS_TO_TICKS( 300 ) );

        xBytesSent = xMessageBufferSend(
            xMessageBuffer,
            pcMessages[ i ],
            strlen( pcMessages[ i ] ) + 1,  /* 包含 \0 */
            pdMS_TO_TICKS( 200 )
        );

        printf( "[MsgProducer] 发送消息 %d: \"%s\" (%lu 字节)\n",
                i + 1, pcMessages[ i ], ( unsigned long ) xBytesSent );
    }

    printf( "[MsgProducer] 所有消息发送完毕\n" );
    vTaskDelete( NULL );
}

/* 消息消费者 */
static void vMessageConsumer( void * pvParameters )
{
    char pcBuffer[ 128 ];
    size_t xReceivedBytes;
    int count = 0;

    ( void ) pvParameters;

    printf( "[MsgConsumer] 启动\n" );

    for( ; ; )
    {
        xReceivedBytes = xMessageBufferReceive(
            xMessageBuffer,
            pcBuffer,
            sizeof( pcBuffer ),
            pdMS_TO_TICKS( 2000 )
        );

        if( xReceivedBytes > 0 )
        {
            count++;
            printf( "[MsgConsumer] 收到消息 %d: \"%s\" (%lu 字节)\n",
                    count, pcBuffer, ( unsigned long ) xReceivedBytes );

            if( strstr( pcBuffer, "结束" ) != NULL )
            {
                printf( "[MsgConsumer] 收到结束消息\n" );
                break;
            }
        }
        else
        {
            printf( "[MsgConsumer] 超时\n" );
            break;
        }
    }

    printf( "[MsgConsumer] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
static void vPhaseController( void * pvParameters )
{
    ( void ) pvParameters;

    /* 阶段 1: 流缓冲区 */
    printf( "\n========================================\n" );
    printf( "阶段 1: 流缓冲区 (Stream Buffer)\n" );
    printf( "========================================\n" );
    printf( "特点: 原始字节流，无消息边界\n" );

    xTaskCreate( vStreamProducer, "SProducer", 1024, NULL, 2, NULL );
    xTaskCreate( vStreamConsumer, "SConsumer", 1024, NULL, 3, NULL );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    /* 阶段 2: 消息缓冲区 */
    printf( "\n========================================\n" );
    printf( "阶段 2: 消息缓冲区 (Message Buffer)\n" );
    printf( "========================================\n" );
    printf( "特点: 保留消息边界，每条消息有长度前缀\n" );

    xTaskCreate( vMessageProducer, "MProducer", 1024, NULL, 2, NULL );
    xTaskCreate( vMessageConsumer, "MConsumer", 1024, NULL, 3, NULL );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    printf( "\n=== 所有缓冲区演示完成，停止调度器 ===\n" );
    vTaskEndScheduler();
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 08: 流缓冲区与消息缓冲区\n" );
    printf( "============================================\n\n" );

    /* 创建流缓冲区 */
    xStreamBuffer = xStreamBufferCreate( STREAM_BUFFER_SIZE, TRIGGER_LEVEL );

    if( xStreamBuffer == NULL )
    {
        printf( "错误: 无法创建流缓冲区!\n" );
        return 1;
    }
    printf( "流缓冲区已创建: 大小=%d 字节, 触发级别=%d\n",
            STREAM_BUFFER_SIZE, TRIGGER_LEVEL );

    /* 创建消息缓冲区 */
    xMessageBuffer = xMessageBufferCreate( STREAM_BUFFER_SIZE );

    if( xMessageBuffer == NULL )
    {
        printf( "错误: 无法创建消息缓冲区!\n" );
        return 1;
    }
    printf( "消息缓冲区已创建: 大小=%d 字节\n\n", STREAM_BUFFER_SIZE );

    xTaskCreate( vPhaseController, "PhaseCtrl", 2048, NULL, 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */