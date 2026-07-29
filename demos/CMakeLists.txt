cmake_minimum_required(VERSION 3.15)
project(freertos_demos C)

# FreeRTOS 内核路径
set(FREERTOS_KERNEL_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../FreeRTOS-Kernel-main")

# 创建 freertos_config 接口库，指向我们的 FreeRTOSConfig.h
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config
    INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

# 选择堆实现 (heap_4 是最常用的)
set(FREERTOS_HEAP "4" CACHE STRING "" FORCE)

# 选择 POSIX 模拟器端口
set(FREERTOS_PORT "GCC_POSIX" CACHE STRING "" FORCE)

# 添加 FreeRTOS 内核子目录
add_subdirectory(${FREERTOS_KERNEL_PATH} FreeRTOS-Kernel)

# 公共编译选项
set(COMMON_FLAGS -Wall -Wextra -g -O0)

# ============================================================
# Demo 1: 基本任务创建与调度
# ============================================================
add_executable(demo01_task_basics
    src/demo01_task_basics.c
)
target_link_libraries(demo01_task_basics freertos_kernel freertos_config pthread)
target_compile_options(demo01_task_basics PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 2: 任务优先级与抢占
# ============================================================
add_executable(demo02_task_priority
    src/demo02_task_priority.c
)
target_link_libraries(demo02_task_priority freertos_kernel freertos_config pthread)
target_compile_options(demo02_task_priority PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 3: 队列 (Queue) 通信
# ============================================================
add_executable(demo03_queue
    src/demo03_queue.c
)
target_link_libraries(demo03_queue freertos_kernel freertos_config pthread)
target_compile_options(demo03_queue PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 4: 二值信号量与互斥量
# ============================================================
add_executable(demo04_semaphore_mutex
    src/demo04_semaphore_mutex.c
)
target_link_libraries(demo04_semaphore_mutex freertos_kernel freertos_config pthread)
target_compile_options(demo04_semaphore_mutex PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 5: 软件定时器
# ============================================================
add_executable(demo05_software_timer
    src/demo05_software_timer.c
)
target_link_libraries(demo05_software_timer freertos_kernel freertos_config pthread)
target_compile_options(demo05_software_timer PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 6: 事件组 (Event Groups)
# ============================================================
add_executable(demo06_event_group
    src/demo06_event_group.c
)
target_link_libraries(demo06_event_group freertos_kernel freertos_config pthread)
target_compile_options(demo06_event_group PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 7: 任务通知 (Task Notifications)
# ============================================================
add_executable(demo07_task_notification
    src/demo07_task_notification.c
)
target_link_libraries(demo07_task_notification freertos_kernel freertos_config pthread)
target_compile_options(demo07_task_notification PRIVATE ${COMMON_FLAGS})

# ============================================================
# Demo 8: 流缓冲区 (Stream Buffer)
# ============================================================
add_executable(demo08_stream_buffer
    src/demo08_stream_buffer.c
)
target_link_libraries(demo08_stream_buffer freertos_kernel freertos_config pthread)
target_compile_options(demo08_stream_buffer PRIVATE ${COMMON_FLAGS})