/*
 * Demo 06 - 事件组 (Event Groups)
 *
 * 学习目标:
 *   1. 学习 xEventGroupCreate() 创建事件组
 *   2. 学习 xEventGroupSetBits() 设置事件位
 *   3. 学习 xEventGroupWaitBits() 等待事件位
 *   4. 理解 "等待任意位" vs "等待所有位"
 *   5. 学习 xEventGroupSync() 同步多个任务
 *
 * 运行方式:
 *   cd build && ./demo06_event_group
 */

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "common.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
/* 事件位定义 */
#define EVENT_BIT_SENSOR_READY      ( 1 << 0 )   /* Bit 0: 传感器就绪 */
#define EVENT_BIT_NETWORK_CONNECTED ( 1 << 1 )   /* Bit 1: 网络已连接 */
#define EVENT_BIT_CONFIG_LOADED     ( 1 << 2 )   /* Bit 2: 配置已加载 */
#define EVENT_BIT_ALL_READY         ( EVENT_BIT_SENSOR_READY | \
                                      EVENT_BIT_NETWORK_CONNECTED | \
                                      EVENT_BIT_CONFIG_LOADED )

#define SYNC_BIT_TASK_A    ( 1 << 0 )
#define SYNC_BIT_TASK_B    ( 1 << 1 )
#define SYNC_BIT_TASK_C    ( 1 << 2 )

/*-----------------------------------------------------------*/
static EventGroupHandle_t xEventGroup = NULL;
static EventGroupHandle_t xSyncEventGroup = NULL;

/*-----------------------------------------------------------*/
/*
 * 第一部分: 事件位的设置和等待
 */

/* 模拟传感器初始化 */
static void vSensorTask( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[Sensor] 正在初始化传感器...\n" );
    vTaskDelay( pdMS_TO_TICKS( 1000 ) );

    printf( "[Sensor] 传感器就绪! 设置事件位\n" );
    xEventGroupSetBits( xEventGroup, EVENT_BIT_SENSOR_READY );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );
    vTaskDelete( NULL );
}

/* 模拟网络连接 */
static void vNetworkTask( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[Network] 正在连接网络...\n" );
    vTaskDelay( pdMS_TO_TICKS( 2000 ) );

    printf( "[Network] 网络已连接! 设置事件位\n" );
    xEventGroupSetBits( xEventGroup, EVENT_BIT_NETWORK_CONNECTED );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );
    vTaskDelete( NULL );
}

/* 模拟配置加载 */
static void vConfigTask( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[Config] 正在加载配置...\n" );
    vTaskDelay( pdMS_TO_TICKS( 1500 ) );

    printf( "[Config] 配置已加载! 设置事件位\n" );
    xEventGroupSetBits( xEventGroup, EVENT_BIT_CONFIG_LOADED );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );
    vTaskDelete( NULL );
}

/* 等待任意一个事件 - 模拟监控任务 */
static void vWaitAnyTask( void * pvParameters )
{
    EventBits_t uxBits;
    ( void ) pvParameters;

    printf( "[WaitAny] 等待任意一个子系统就绪...\n" );

    uxBits = xEventGroupWaitBits(
        xEventGroup,
        EVENT_BIT_ALL_READY,    /* 要等待的位 */
        pdFALSE,                /* 不自动清除 */
        pdFALSE,                /* pdFALSE = 等待任意位 (OR) */
        pdMS_TO_TICKS( 5000 )   /* 超时 */
    );

    if( uxBits & EVENT_BIT_SENSOR_READY )
    {
        printf( "[WaitAny] 传感器已就绪!\n" );
    }
    if( uxBits & EVENT_BIT_NETWORK_CONNECTED )
    {
        printf( "[WaitAny] 网络已连接!\n" );
    }
    if( uxBits & EVENT_BIT_CONFIG_LOADED )
    {
        printf( "[WaitAny] 配置已加载!\n" );
    }

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );
    vTaskDelete( NULL );
}

/* 等待所有事件 - 模拟系统启动 */
static void vWaitAllTask( void * pvParameters )
{
    EventBits_t uxBits;
    ( void ) pvParameters;

    printf( "[WaitAll] 等待所有子系统就绪...\n" );

    uxBits = xEventGroupWaitBits(
        xEventGroup,
        EVENT_BIT_ALL_READY,    /* 要等待的位 */
        pdTRUE,                 /* 自动清除已设置的位 */
        pdTRUE,                 /* pdTRUE = 等待所有位 (AND) */
        pdMS_TO_TICKS( 10000 )  /* 超时 */
    );

    if( ( uxBits & EVENT_BIT_ALL_READY ) == EVENT_BIT_ALL_READY )
    {
        printf( "[WaitAll] *** 所有子系统就绪! 系统启动! ***\n" );
    }
    else
    {
        printf( "[WaitAll] 超时! 部分子系统未就绪 (0x%lx)\n",
                ( unsigned long ) uxBits );
    }

    vTaskDelay( pdMS_TO_TICKS( 1000 ) );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
/*
 * 第二部分: 任务同步 (xEventGroupSync)
 */

static void vSyncTaskA( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[SyncTaskA] 开始执行第一阶段工作...\n" );
    vTaskDelay( pdMS_TO_TICKS( 800 ) );
    printf( "[SyncTaskA] 第一阶段完成!\n" );

    /* 同步点: 等待所有任务到达 */
    printf( "[SyncTaskA] 到达同步点, 等待其他任务...\n" );
    xEventGroupSync( xSyncEventGroup,
                     SYNC_BIT_TASK_A,     /* 本任务设置的位 */
                     EVENT_BIT_ALL_READY, /* 等待所有位 */
                     pdMS_TO_TICKS( 5000 ) );

    printf( "[SyncTaskA] >>> 所有任务已同步! 继续执行第二阶段 <<<\n" );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    printf( "[SyncTaskA] 任务完成\n" );
    vTaskDelete( NULL );
}

static void vSyncTaskB( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[SyncTaskB] 开始执行第一阶段工作...\n" );
    vTaskDelay( pdMS_TO_TICKS( 1200 ) );
    printf( "[SyncTaskB] 第一阶段完成!\n" );

    printf( "[SyncTaskB] 到达同步点, 等待其他任务...\n" );
    xEventGroupSync( xSyncEventGroup,
                     SYNC_BIT_TASK_B,
                     EVENT_BIT_ALL_READY,
                     pdMS_TO_TICKS( 5000 ) );

    printf( "[SyncTaskB] >>> 所有任务已同步! 继续执行第二阶段 <<<\n" );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    printf( "[SyncTaskB] 任务完成\n" );
    vTaskDelete( NULL );
}

static void vSyncTaskC( void * pvParameters )
{
    ( void ) pvParameters;

    printf( "[SyncTaskC] 开始执行第一阶段工作...\n" );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );
    printf( "[SyncTaskC] 第一阶段完成!\n" );

    printf( "[SyncTaskC] 到达同步点, 等待其他任务...\n" );
    xEventGroupSync( xSyncEventGroup,
                     SYNC_BIT_TASK_C,
                     EVENT_BIT_ALL_READY,
                     pdMS_TO_TICKS( 5000 ) );

    printf( "[SyncTaskC] >>> 所有任务已同步! 继续执行第二阶段 <<<\n" );
    vTaskDelay( pdMS_TO_TICKS( 500 ) );

    printf( "[SyncTaskC] 任务完成\n" );
    vTaskDelete( NULL );
}

/*-----------------------------------------------------------*/
static void vPhaseController( void * pvParameters )
{
    ( void ) pvParameters;

    /* 阶段 1: 事件位等待 */
    printf( "\n========================================\n" );
    printf( "阶段 1: 事件位设置与等待\n" );
    printf( "========================================\n" );

    xTaskCreate( vSensorTask, "Sensor", 1024, NULL, 2, NULL );
    xTaskCreate( vNetworkTask, "Network", 1024, NULL, 2, NULL );
    xTaskCreate( vConfigTask, "Config", 1024, NULL, 2, NULL );
    xTaskCreate( vWaitAnyTask, "WaitAny", 1024, NULL, 3, NULL );
    xTaskCreate( vWaitAllTask, "WaitAll", 1024, NULL, 4, NULL );

    /* 等待阶段 1 完成 */
    vTaskDelay( pdMS_TO_TICKS( 6000 ) );

    /* 阶段 2: 任务同步 */
    printf( "\n========================================\n" );
    printf( "阶段 2: 任务同步 (xEventGroupSync)\n" );
    printf( "========================================\n" );

    xTaskCreate( vSyncTaskA, "SyncA", 1024, NULL, 2, NULL );
    xTaskCreate( vSyncTaskB, "SyncB", 1024, NULL, 2, NULL );
    xTaskCreate( vSyncTaskC, "SyncC", 1024, NULL, 2, NULL );

    vTaskDelay( pdMS_TO_TICKS( 5000 ) );

    printf( "\n=== 所有事件组演示完成，停止调度器 ===\n" );
    vTaskEndScheduler();
}

/*-----------------------------------------------------------*/
int main( void )
{
    printf( "============================================\n" );
    printf( "FreeRTOS Demo 06: 事件组 (Event Groups)\n" );
    printf( "============================================\n\n" );

    xEventGroup = xEventGroupCreate();
    xSyncEventGroup = xEventGroupCreate();

    if( ( xEventGroup == NULL ) || ( xSyncEventGroup == NULL ) )
    {
        printf( "错误: 无法创建事件组!\n" );
        return 1;
    }

    printf( "事件组已创建\n" );
    printf( "  - EventBit 0: 传感器就绪\n" );
    printf( "  - EventBit 1: 网络连接\n" );
    printf( "  - EventBit 2: 配置加载\n\n" );

    xTaskCreate( vPhaseController, "PhaseCtrl", 2048, NULL, 1, NULL );

    printf( "启动调度器...\n\n" );
    vTaskStartScheduler();

    printf( "错误: 调度器退出!\n" );
    return 0;
}

/* FreeRTOS 回调函数在 common.h 中提供 */