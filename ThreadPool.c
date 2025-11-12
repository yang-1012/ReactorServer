#include "ThreadPool.h"
#include "WorkerThread.h"

struct ThreadPool* threadPoolInit(struct EventLoop* mainLoop, int count) {
    struct ThreadPool* threadPool = (struct ThreadPool*)malloc(sizeof(struct ThreadPool));
    threadPool->mainLoop = mainLoop;
    threadPool->threadNum = count;
    // todo:这个地方反而没用指针数组了
    threadPool->workerThreads = (struct WorkerThread*)malloc(sizeof(struct WorkerThread) * count);
    threadPool->index = 0;
    threadPool->isStart = false;
    return threadPool;
}

void threadPoolRun(struct ThreadPool* pool) {
    // 条件为真，程序正常执行
    // assert(pool && !pool->isStart);
    if (!pool || pool->isStart)
    {
        printf("error: threadPoolRun");
    }
    // 检查是否是主线程
    if (pool->mainLoop->threadID != pthread_self())
    {
        exit(0);
    }
    pool->isStart = true;
    if (pool->threadNum)
    {
        for (int i = 0; i < pool->threadNum; ++i)
        {
            workerThreadInit(&pool->workerThreads[i], i);
            workerThreadRun(&pool->workerThreads[i]);
        }
    }
}

struct EventLoop* takeWorkerEventLoop(struct ThreadPool* pool) {
    assert(pool->isStart);
    if (pool->mainLoop->threadID != pthread_self())
    {
        exit(0);
    }

    // 先取出主线程的EventLoop作为反应堆模型，以防线程池里子线程个数为0
    struct EventLoop* evLoop = pool->mainLoop;
    // 如果线程池里子线程个数大于0
    if (pool->threadNum > 0)
    {
        // 每个工作线程都有一个evLoop实例
        evLoop = pool->workerThreads[pool->index].evLoop;
        pool->index = ++pool->index % pool->threadNum;
    }
    return evLoop;
}