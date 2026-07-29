/*
 * Demo 04 - 二值信号量与互斥量
 *
 * 学习目标:
 *   1. 理解二值信号量 (Binary Semaphore) 的用途: 同步/通知
 *   2. 理解互斥量 (Mutex) 的用途: 资源保护
 *   3. 学习优先级反转 (Priority Inversion) 问题
 *   4. 学习互斥量的优先级继承 (Priority Inheritance) 机制
 *   5. 学习计数信号量 (Counting Semaphore)
 *
 * 运行方式:
 *   cd build && ./demo04_semaphore_mutex
 */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
static SemaphoreHandle_t xBinarySemaphore = NULL;
static SemaphoreHandle_t xMutex = NULL;
static SemaphoreHandle_t xCountingSemaphore = NULL;

/*-----------------------------------------------------------*/
/*
 * 第一部分: 二值信号量 - 用于任务间同步
 *
 * 场景: 一个任务等待另一个任务完成某个事件
 */

/* 事件触发任务 - 模拟某个事件发生 */
static void vEventTriggerTask( void * pvParameters )
{
    int i;
    ( void ) pvParameters;

    printf( "[EventTrigger] 启动, 将触发 3 次事件\n" );

    for( i = 0; i < 3; i++ )
    {
        vTaskDelay( pdMS_TO_TICKS( 500 ) );

        printf( "[EventTrigger] 事件 %d 发生! 释放信号量\n", i + 1 );

        /* 释放二值信号量，通知等待任务 */
        xSemaphoreGive( xBinarySemaphore );
    }

    printf( "[EventTrigger] 所有事件触发完毕\n" );
    vTaskDelete( NULL );
}

/* 事件等待任务 - 等待信号量 */
static void vEventWaitTask( void * pvParameters )
{
    int count = 0;
    ( void ) pvParameters;

    printf( "[EventWait] 启动, 等待事件信号...\n" );

    for( ; ; )
    {
        /* 阻塞等待信号量，超时 3 秒 */
        if( xSemaphoreTake( xBinarySemaphore, pdMS_TO_TICKS( 3000 ) ) == pdTRUE )
        {
            count++;
            printf( "[EventWait] 收到事件 %d 的信号!\n", count );
        }
        else
        {
            printf( "[EventWait] 超时，没有更多事件\n" );
            break;
        }
    }

    printf( "[EventWait] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 第二部分: 互斥量 - 用于保护共享资源
 *
 * 场景: 多个任务访问同一个共享资源 (如 printf)
 */

/* 模拟共享资源 */
static volatile uint32_t ulSharedResource = 0;

static void vAccessResourceTask( void * pvParameters )
{
    const char * pcTaskName = ( const char * ) pvParameters;
    int i;

    printf( "[%s] 启动, 将访问共享资源\n", pcTaskName );

    for( i = 0; i < 3; i++ )
    {
        /* 获取互斥量 */
        printf( "[%s] 请求互斥量...\n", pcTaskName );

        if( xSemaphoreTake( xMutex, pdMS_TO_TICKS( 1000 ) ) == pdTRUE )
        {
            printf( "[%s] 获得互斥量, 开始操作共享资源\n", pcTaskName );

            /* 临界区开始 */
            ulSharedResource++;
            printf( "[%s] 共享资源值 = %lu\n", pcTaskName, ( unsigned long ) ulSharedResource );

            /* 模拟一些处理时间 */
            vTaskDelay( pdMS_TO_TICKS( 100 ) );

            printf( "[%s] 操作完成, 释放互斥量\n", pcTaskName );
            /* 临界区结束 */
            xSemaphoreGive( xMutex );
        }
        else
        {
            printf( "[%s] 获取互斥量超时!\n", pcTaskName );
        }

        vTaskDelay( pdMS_TO_TICKS( 200 ) );
    }

    printf( "[%s] 任务完成\n", pcTaskName );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 第三部分: 计数信号量
 *
 * 场景: 管理有限数量的资源 (如缓冲区槽位)
 */

static void vCountingProducerTask( void * pvParameters )
{
    int i;
    ( void ) pvParameters;

    printf( "[CountProducer] 启动, 将产生 5 个资源\n" );

    for( i = 0; i < 5; i++ )
    {
        vTaskDelay( pdMS_TO_TICKS( 300 ) );

        /* 释放计数信号量 - 表示有一个资源可用 */
        xSemaphoreGive( xCountingSemaphore );
        printf( "[CountProducer] 生产资源 %d, 计数=%lu\n",
                i + 1, ( unsigned long ) uxSemaphoreGetCount( xCountingSemaphore ) );
    }

    printf( "[CountProducer] 生产完毕\n" );
    vTaskDelete( NULL );
}

static void vCountingConsumerTask( void * pvParameters )
{
    int consumed = 0;
    ( void ) pvParameters;

    printf( "[CountConsumer] 启动, 等待消费资源\n" );

    for( ; ; )
    {
        if( xSemaphoreTake( xCountingSemaphore, pdMS_TO_TICKS( 1000 ) ) == pdTRUE )
        {
            consumed++;
            printf( "[CountConsumer] 消费资源 %d, 剩余计数=%lu\n",
                    consumed, ( unsigned long ) uxSemaphoreGetCount( xCountingSemaphore ) );
        }
        else
        {
            printf( "[CountConsumer] 超时, 共消费 %d 个资源\n", consumed );
            break;
        }

        vTaskDelay( pdMS_TO_TICKS( 200 ) );
    }

    printf( "[CountConsumer] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/* 阶段控制任务 */
static void vPhaseController( void * pvParameters )
{
    ( void ) pvParameters;

    /* 阶段 1: 二值信号量演示 */
    printf( "\n========================================\n" );
    printf( "阶段 1: 二值信号量 (任务同步)\n" );
    printf( "========================================\n" );

    xTaskCreate( vEventTriggerTask, "EvtTrig", 1024, NULL, 2, NULL );
    xTaskCreate( vEventWaitTask, "EvtWait", 1024, NULL, 3, NULL );

    /* 等待阶段 1 完成 */
    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    /* 阶段 2: 互斥量演示 */
    printf( "\n========================================\n" );
    printf( "阶段 2: 互斥量 (资源保护)\n" );
    printf( "========================================\n" );

    ulSharedResource = 0;
    xTaskCreate( vAccessResourceTask, "ResA", 1024, "ResA", 2, NULL );
    xTaskCreate( vAccessResourceTask, "ResB", 1024, "ResB", 3, NULL );

    /* 等待阶段 2 完成 */
    vTaskDelay( pdMS_TO_TICKS( 4000 ) );

    /* 阶段 3: 计数信号量演示 */
    printf( "\n========================================\n" );
    printf( "阶段 3: 计数信号量 (资源计数)\n" );
    printf( "========================================\n" );

    xTaskCreate( vCountingProducerTask, "CntProd", 1024, NULL, 2, NULL );
    xTaskCreate( vCountingConsumerTask, "CntCons", 1024, NULL, 3, NULL );

    /* 等待所有阶段完成 */
    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    printf( "\n=== 所有演示完成，停止调度器 ===\n" );
    vTaskEndScheduler();
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 04: 信号量与互斥量\n" );
    printf( "============================================\n\n" );

    /* 创建二值信号量 (初始状态: 空) */
    xBinarySemaphore = xSemaphoreCreateBinary();
    if( xBinarySemaphore == NULL )
    {
        printf( "错误: 无法创建二值信号量!\n" );
        return 1;
    }
    printf( "二值信号量已创建\n" );

    /* 创建互斥量 */
    xMutex = xSemaphoreCreateMutex();
    if( xMutex == NULL )
    {
        printf( "错误: 无法创建互斥量!\n" );
        return 1;
    }
    printf( "互斥量已创建\n" );

    /* 创建计数信号量 (最大计数=10, 初始计数=0) */
    xCountingSemaphore = xSemaphoreCreateCounting( 10, 0 );
    if( xCountingSemaphore == NULL )
    {
        printf( "错误: 无法创建计数信号量!\n" );
        return 1;
    }
    printf( "计数信号量已创建 (最大=10, 初始=0)\n\n" );

    /* 创建阶段控制任务 */
    xTaskCreate( vPhaseController, "PhaseCtrl", 2048, NULL, 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */