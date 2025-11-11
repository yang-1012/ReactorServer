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
    thread->evLoop = eventLoopInitEx(thread->name);
    eventLoopRun(thread->evLoop);
    // 初始化evLoop

}
void workerThreadRun(struct WorkerThread* thread) {
    // 第二个参数，线程属性
    // 第四个参数回调函数传参之所以是thread, 是因为任务都在thread结构体里的evLoop
    pthread_create(&thread->threadID, NULL, subThreadRunning, thread);
}

