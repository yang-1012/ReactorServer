#include "Dispatcher.h"
#include <sys/select.h>
#include <stdlib.h>
#include <stdio.h>

#define MAX 1024


/* select函数原型：int select(int nfds, fd_set *readfds, fd_set *writefds,fd_set *exceptfds, struct timeval *timeout);
 * select 的第二、第三（以及第四个）参数既是“传入”也是“传出”参数：
 * 调用时你把要监视的 fd 集合传入，返回时这些 fd_set 会被修改为“只包含就绪的 fd”的集合（即输出结果）
 */
struct SelectData {
    fd_set readSet;   // fd_set 有1024个标志位
    fd_set writeSet;
};

static void* selectInit();
static int selectAdd(struct Channel* channel, struct EventLoop* evLoop);
static int selectRemove(struct Channel* channel, struct EventLoop* evLoop);
static int selectModify(struct Channel* channel, struct EventLoop* evLoop);
static int selectDispatch(struct EventLoop* evLoop, int timeout); // 单位: s
static int selectClear(struct EventLoop* evLoop);
// 为了代码简洁，封装两个函数来设置和清除fd_set
static void setFdSet(struct Channel* channel, struct SelectData* data);
static void clearFdSet(struct Channel* channel, struct SelectData* data);

struct Dispatcher SelectDispatcher = {
    .init = selectInit,
    .add = selectAdd,
    .remove = selectRemove,
    .modify = selectModify,
    .dispatch = selectDispatch,
    .clear = selectClear
};

static void* selectInit() {
    struct SelectData* data = (struct SelectData*)malloc(sizeof(struct SelectData));
    FD_ZERO(&data->readSet);
    FD_ZERO(&data->writeSet);
    return data;
}

static void setFdSet(struct Channel* channel, struct SelectData* data)
{
    if (channel->events & ReadEvent)
    {
        FD_SET(channel->fd, &data->readSet);
    }
    if (channel->events & WriteEvent)
    {
        FD_SET(channel->fd, &data->writeSet);
    }
}
static void clearFdSet(struct Channel* channel, struct SelectData* data)
{
    if (channel->events & ReadEvent)
    {
        FD_CLR(channel->fd, &data->readSet);
    }
    if (channel->events & WriteEvent)
    {
        FD_CLR(channel->fd, &data->writeSet);
    }
}

static int selectAdd(struct Channel* channel, struct EventLoop* evLoop) {

    struct SelectData* data = (struct SelectData*)evLoop->dispatcherData;

    // 为什么是channel->fd >= MAX? 
    // 因为 fd_set 是按 fd 值的索引位来存放的（一个位数组）
    if (channel->fd >= MAX)
    {
        return -1;
    }
    setFdSet(channel, data);
    return 0;
}

static int selectRemove(struct Channel* channel, struct EventLoop* evLoop) {

    struct SelectData* data = (struct SelectData*)evLoop->dispatcherData;
    // 通过 channel 释放对应的 TcpConnection 资源
    channel->destoryCallback(channel->arg);
    clearFdSet(channel, data);
    return 0;
}

static int selectModify(struct Channel* channel, struct EventLoop* evLoop) {
    struct SelectData* data = (struct SelectData*)evLoop->dispatcherData;

    clearFdSet(channel, data);
    setFdSet(channel, data);
    return 0;
}

static int selectDispatch(struct EventLoop* evLoop, int timeout) {
    struct SelectData* data = (struct SelectData*)evLoop->dispatcherData;
    struct timeval val;
    val.tv_sec = timeout;
    val.tv_usec = 0;
    // 因为select的第二，三，四个参数是传入传出参数，会被内核修改，为了保存原始数据，所以用一个临时变量
    fd_set rdtmp = data->readSet;
    fd_set wrtmp = data->writeSet;
    int count = select(MAX, &rdtmp, &wrtmp, NULL, &val);
    if (count == -1)
    {
        perror("select:");
        exit(0);
    }
    // 处理读写事件
    for (int i = 0; i < MAX; ++i) {
        if (FD_ISSET(i, &rdtmp))
        {
            // todo: 待添加
            // evLoop的激活函数
            eventActivate(evLoop, i, ReadEvent);
        }

        if (FD_ISSET(i, &wrtmp))
        {
            // todo: 待添加
            eventActivate(evLoop, i, WriteEvent);
        } 
    }
    
    return 0;
}

static int selectClear(struct EventLoop* evLoop) {
    struct SelectData* data = (struct SelectData*)evLoop->dispatcherData;
    free(data);
    return 0;
}
