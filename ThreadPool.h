#pragma once
#include "EventLoop.h"
#include "WorkerThread.h"
#include <stdbool.h>

struct ThreadPool {

    // 主线程的反应堆模型
    struct EventLoop* mainLoop;
    bool isStart;
    int threadNum;
    struct WorkerThread* workerThreads;   // 暂时理解成线程数组
    int index; // 通过index下标访问workerThreads来拿到子线程
};

// 初始化线程池
// param1: EveentLoop实例
struct ThreadPool* threadPoolInit(struct EventLoop* mainLoop, int count);

// 启动线程池
void threadPoolRun(struct ThreadPool* pool);

// 取出线程池中的某个子线程的反应堆实例
struct EventLoop* takeWorkerEventLoop(struct ThreadPool* pool);