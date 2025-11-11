#include "EventLoop.h"
#include <sys/socket.h>

// 初始化
struct EventLoop* eventLoopInit() {
    return eventLoopInitEx(NULL);
}

// 写数据
void taskWakeUp(struct EventLoop* evLoop) {
    // const char* msg = "我是要成为海贼王的男人!!!";
    const char* msg = "我是要成为海贼王的男人!!!";
    // 用于唤醒子线程
    write(evLoop->socketPair[0], msg, strlen(msg));

}

// 读数据
int readLocalMessage(void* arg) {
    // 本地套接字间通信
    struct EventLoop* evLoop = (struct EventLoop*) arg;
    char buf[256];
    read(evLoop->socketPair[0], buf, sizeof(buf));
    return 0;
}
struct EventLoop* eventLoopInitEx(const char* threadName) {

    // 分配地址
    struct EventLoop* evLoop = (struct EventLoop*)malloc(sizeof(struct EventLoop));
    evLoop->isQuit = false;
    evLoop->dispatcher = &EpollDispatcher;
    // evLoop->dispatcher被赋值为&EpollDispatcher,那么再指向init函数指针就是EpollDispatcher里的init函数
    evLoop->dispatcherData = evLoop->dispatcher->init();

    evLoop->head = evLoop->tail = NULL;
    evLoop->channelMap = channelMapInit(128);

    evLoop->threadID = pthread_self();
    pthread_mutex_init(&evLoop->mutex, NULL);
    strcpy(evLoop->threadName, threadName == NULL? "MainThread" : threadName);

    int ret = socketpair(AF_UNIX, SOCK_STREAM, 0, evLoop->socketPair); //AF_UNIX是本地套接字间通信
    if (ret == -1)
    {
        perror("socketpair");
        exit(0);
    }
    // 指定规则: evLoop->socketPair[0] 发送数据, evLoop->socketPair[1] 接收数据
    struct Channel* channel = ChannelInit(evLoop->socketPair[1], ReadEvent, 
        readLocalMessage, NULL,  evLoop);
    // channel 添加到任务队列
    eventLoopAddTask(evLoop, channel, ADD);
    return evLoop;
}

int eventLoopRun(struct EventLoop* evLoop) {
    // 断言函数，如果条件为真，继续执行；如果条件为假，终止程序并打印错误信息
    assert(evLoop != NULL); // 

    if (evLoop->threadID != pthread_self()) {
        // 只能在创建该EventLoop的线程中运行
        return -1;
    }
    // 启动反应堆模型（调用事件分发器）
    struct Dispatcher* dispatcher = evLoop->dispatcher;
    while (!evLoop->isQuit ) {
        // 对应三大I/O多路复用模型的事件分发函数
        // 当主线程调用了taskWakeUp函数，子线程是从这个地方解除阻塞的
        dispatcher->dispatch(evLoop, 2); // 超时时间10s
        // 线程阻塞在上面事件分发，子线程被唤醒后需要处理任务队列
        eventLoopProcessTask(evLoop);
    }
    return 0;
}

int eventActivate(struct EventLoop* evLoop, int fd, int event) {
    if (evLoop == NULL || fd < 0) {
        return -1;
    }
    /* 取出channel
     * 这里就能看出ChannelMap结构体里的list是一个二级指针(指针数组)，里面存放的是channel*的指针
     */ 
    
    struct Channel* channel = evLoop->channelMap->list[fd];
    assert(fd == channel->fd);
    // 判断fd的读写事件
    if (event & ReadEvent && channel->readCallback)
    {
        channel->readCallback(channel->arg);
    }

    if (event & WriteEvent && channel->writeCallback) 
    {
        channel->writeCallback(channel->arg);
    }
    
    return 0;
}

int eventLoopAddTask(struct EventLoop* evLoop, struct Channel* channel, int type) {
    // 由于主线程和子线程对evLoop都可能有操作
    // 加锁
    pthread_mutex_init(&evLoop->mutex, NULL);
    struct ChannelElement* node = (struct ChannelElement*)malloc(sizeof(struct ChannelElement));
    node->type = type;
    node->channel = channel;
    node->next = NULL;

    // 将节点添加到链表
    // 空链表
    if (evLoop->head == NULL ) 
    {
        evLoop->head = evLoop->tail = node;
    }
    else
    {
        evLoop->tail->next = node;
        evLoop->tail = node;
    }
    pthread_mutex_unlock(&evLoop->mutex);
    // 处理节点
    /*
    * 细节: 
    *   1. 对于链表节点的添加: 可能是当前线程也可能是其他线程(主线程)
    *       1). 修改fd的事件, 当前子线程发起, 当前子线程处理
    *       2). 添加新的fd, 添加任务节点的操作是由主线程发起的
    *   2. 不能让主线程处理任务队列, 需要由当前的子线程取处理
    */
    if (evLoop->threadID == pthread_self())
    {
        // 当前子线程(基于子线程的角度分析)
        eventLoopProcessTask(evLoop);
    }
    else
    {
        // 主线程 -- 告诉子线程处理任务队列中的任务
        // 1. 子线程在工作 2. 子线程被阻塞了:select, poll, epoll

        // 主线程唤醒子线程
        taskWakeUp(evLoop);
    }

    return 0;
}

int eventLoopProcessTask(struct EventLoop* evLoop) {
    pthread_mutex_lock(&evLoop->mutex);
    
    // 取出头节点
    struct ChannelElement* head = evLoop->head;
    while (head != NULL)
    {
        struct Channel* channel = head->channel;
        if (head->type == ADD)
        {
            // 添加
            eventLoopAdd(evLoop, channel);
        }
        else if (head->type == DELETE)
        {
            // 删除
            eventLoopRemove(evLoop, channel);
        }
        else if (head->type == MODIFY)
        {
            // 修改
            eventLoopModify(evLoop, channel);
        }
        struct ChannelElement* tmp = head;
        head = head->next;
        free(tmp);
    }
    // 到此，任务队列已经走完为空，重新初始化
    evLoop->head = evLoop->tail = NULL;
    pthread_mutex_unlock(&evLoop->mutex);
    return 0;
}

int eventLoopAdd(struct EventLoop* evLoop, struct Channel* channel) {
    int fd = channel->fd;
    struct ChannelMap* channelMap = evLoop->channelMap;
    
    // 因为map的索引和fd是一一对应关系
    if (fd >= channelMap->size) 
    {
        // 扩容
        if (!makeMapRoom(channelMap, fd, sizeof(struct Channel*)))
            return -1;
    }

    // 通过EventLoop的dispatcher
    if (channelMap->list[fd] == NULL)
    {
        channelMap->list[fd] = channel;
        evLoop->dispatcher->add(channel, evLoop);
    }

    return 0;
}

int eventLoopRemove(struct EventLoop* evLoop, struct Channel* channel) {
    int fd = channel->fd;
    struct ChannelMap* channelMap = evLoop->channelMap;
    if (fd >= channelMap->size)
    {
        return -1;
    }
    int ret = evLoop->dispatcher->remove(channel, evLoop);
    return ret;
}

int eventLoopModify(struct EventLoop* evLoop, struct Channel* channel) {
    int fd = channel->fd;
    struct ChannelMap* channelMap = evLoop->channelMap;

    if (channelMap->list[fd] == NULL)
    {
        return -1;
    }
    int ret = evLoop->dispatcher->modify(channel, evLoop);
    return ret;
}

int destoryChannel(struct EventLoop* evLoop, struct Channel* channel) {
    // 删除map里fd和channel的对应关系
    struct ChannelMap* map = evLoop->channelMap;
    map->list[channel->fd] = NULL;

    // 关闭fd
    close(channel->fd);
    // free channel
    free(channel);
    return 0;
}