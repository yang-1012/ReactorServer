#include "WorkerThread.h"

// 函数形参传进来的直接就是WorkerThread*类型的指针，不用再在函数内部malloc
int workerThreadInit(struct WorkerThread* thread, int index) {
    /*index：该线程在线程池里的编号*/
    thread->evLoop = NULL;
    thread->threadID = 0;
    sprintf(thread->name, "SubThread-%d", index);
    pthread_mutex_init(&thread->mutex, NULL);
    pthread_cond_init(&thread->cond, NULL);
    return 0;
}

// 子线程的回调函数
void* subThreadRunning(void* arg) {
    struct WorkerThread* thread = (struct WorkerThread*) arg;
    // 因为主线程也要操作evLoop
    pthread_mutex_lock(&thread->mutex);
    thread->evLoop = eventLoopInitEx(thread->name);
    pthread_mutex_unlock(&thread->mutex);
    // 唤醒至少一个正在通过 pthread_cond_wait() 等待该条件变量 cond 的线程
    pthread_cond_signal(&thread->cond);
    eventLoopRun(thread->evLoop);
    // 初始化evLoop
    return NULL;
}

void workerThreadRun(struct WorkerThread* thread) {
    // 第二个参数，线程属性
    // 第四个参数回调函数传参之所以是thread, 是因为任务都在thread结构体里的evLoop
    pthread_create(&thread->threadID, NULL, subThreadRunning, thread);
    /*主线程调用完pthread_create之后，主线程就已经结束了，此时不知道子线程的回调函数是否结束，因此需要阻塞主线程
     * 等待子线程回调函数结束，就用到了条件变量*/
    pthread_mutex_lock(&thread->mutex);
    while (thread->evLoop != NULL)
    {
        pthread_cond_wait(&thread->cond, &thread->mutex);
    }
    pthread_mutex_unlock(&thread->mutex);
}

