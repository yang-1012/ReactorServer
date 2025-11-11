#pragma once
#include <pthread.h>
#include "EventLoop.h"

struct WorkerThread 
{
    pthread_t threadID; // ID
    char name[24];
    pthread_mutex_t mutex;  // 互斥锁
    pthread_cond_t cond;    // 条件变量
    struct EventLoop* evLoop;   // 反应堆模型
};

// 线程初始化函数
int workerThreadInit(struct WorkerThread* thread, int index);

// 启动线程
void workerThreadRun(struct WorkerThread* thread);