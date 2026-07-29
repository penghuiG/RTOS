/*
 * common.h - 各 demo 共用的回调函数实现
 *
 * 每个 demo 都需要提供 FreeRTOS 要求的回调函数，
 * 此头文件提供统一的实现，避免重复代码。
 */

#ifndef COMMON_H
#define COMMON_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

/*-----------------------------------------------------------*/
/* 内存分配失败钩子 */
void vApplicationMallocFailedHook( void )
{
    printf( "ERROR: 内存分配失败!\n" );
    for( ; ; )
    {
    }
}

/*-----------------------------------------------------------*/
/* 栈溢出钩子 */
void vApplicationStackOverflowHook( TaskHandle_t xTask, char * pcTaskName )
{
    ( void ) xTask;
    printf( "ERROR: 任务 '%s' 栈溢出!\n", pcTaskName );
    for( ; ; )
    {
    }
}

/*-----------------------------------------------------------*/
/* 静态内存分配: 提供空闲任务内存 */
void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer,
                                     StackType_t ** ppxIdleTaskStackBuffer,
                                     StackType_t * pulIdleTaskStackSize )
{
    static StaticTask_t xIdleTaskTCB;
    static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

/*-----------------------------------------------------------*/
/* 静态内存分配: 提供定时器任务内存 */
void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer,
                                      StackType_t ** ppxTimerTaskStackBuffer,
                                      StackType_t * pulTimerTaskStackSize )
{
    static StaticTask_t xTimerTaskTCB;
    static StackType_t uxTimerTaskStack[ configTIMER_TASK_STACK_DEPTH ];

    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

#endif /* COMMON_H */