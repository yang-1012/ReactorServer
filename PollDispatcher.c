#include "Dispatcher.h"
#include <poll.h>
#include <stdlib.h>
#include <stdio.h>

#define Max 1024

struct PollData {
    int maxfd;
    struct pollfd fds[Max]; // 这里直接用数组，不用数组指针，不同于epoll的struct epoll_event包含多个结构体成员
};

static void* pollInit();
static int pollAdd(struct Channel* channel, struct EventLoop* evLoop);
static int pollRemove(struct Channel* channel, struct EventLoop* evLoop);
static int pollModify(struct Channel* channel, struct EventLoop* evLoop);
static int pollDispatch(struct EventLoop* evLoop, int timeout); // 单位: s
static int pollClear(struct EventLoop* evLoop);

struct Dispatcher PollDisoatcher = {
    .init = pollInit,
    .add = pollAdd,
    .remove = pollRemove,
    .modify = pollModify,
    .dispatch = pollDispatch,
    .clear = pollClear
};
/* pollfd结构体定义
    struct pollfd {
        int   fd;         // file descriptor 
        short events;     // requested events 
        short revents;    // returned events 
};
*/
    

static void* pollInit() {
    struct PollData* data = (struct PollData*)malloc(sizeof(struct PollData));
    data->maxfd = -1; // 初始时没有任何fd
    for (int i = 0; i < Max; i++) {
        data->fds[i].fd = -1; // 标记为无效fd
        data->fds[i].events = 0;
        data->fds[i].revents = 0;
    }
    return data;
}

static int pollAdd(struct Channel* channel, struct EventLoop* evLoop) {
    struct PollData* data = (struct PollData*)evLoop->dispatcherData;
    int events = 0;
    if (channel->events & ReadEvent)
    {
        events |= POLLIN;
    }
    if (channel->events & WriteEvent)
    {
        events |= POLLOUT;
    }

    int i = 0;
    for (; i < Max; ++i)
    {
        // 找到数组中闲置的位置
        if (data->fds[i].fd == -1)
        {
            data->fds[i].events = events;
            data->fds[i].fd = channel->fd;
            data->maxfd = i > data->maxfd ? i : data->maxfd;
            break;
        }
    }
    // 增加判断，如果数量已经超过MAX了，后续就不做处理了
    if (i >= Max)
    {
        return -1;
    }
    return 0;
}

static int pollRemove(struct Channel* channel, struct EventLoop* evLoop) {
    struct PollData* data = (struct PollData*)evLoop->dispatcherData;
    int i = 0;
    for (; i < Max; ++i)
    {
        if (data->fds[i].fd == channel->fd)
        {
            data->fds[i].events = 0;
            data->fds[i].revents = 0;
            data->fds[i].fd = -1;
            break;
        }
    }
    // 通过 channel 释放对应的 TcpConnection 资源
    // channel->destroyCallback(channel->arg); todo: 待添加
    if (i >= Max)
    {
        return -1;
    }
    return 0;
}

static int pollModify(struct Channel* channel, struct EventLoop* evLoop)
{
    struct PollData* data = (struct PollData*)evLoop->dispatcherData;
    int events = 0;
    if (channel->events & ReadEvent)
    {
        events |= POLLIN;
    }
    if (channel->events & WriteEvent)
    {
        events |= POLLOUT;
    }
    int i = 0;
    for (; i < Max; ++i)
    {
        if (data->fds[i].fd == channel->fd)
        {
            data->fds[i].events = events;
            break;
        }
    }
    if (i >= Max)
    {
        return -1;
    }
    return 0;
}

// 知道evLoop里面哪些文件描述符就绪
static int pollDispatch(struct EventLoop* evLoop, int timeout)
{
    struct PollData* data = (struct PollData*)evLoop->dispatcherData;
    // data->maxfd+1是为了确保数组中所有有效的fd都被检测到，
    int count = poll(data->fds, data->maxfd+1, timeout * 1000);
    if (count == -1)
    {
        perror("poll");
        exit(0);
    }
    /* 遍历所有的文件描述符，查看哪些就绪了
     * 这里还不能判断i < count,因为poll返回的count只是表示有多少个fd就绪了，
     * 但并不表示这些就绪的fd在数组中的位置是连续的
     */ 

    for (int i = 0; i <= data->maxfd; ++i)
    {
        if (data->fds[i].fd == -1)
        {
            continue;
        }
        
        if (data->fds[i].revents & POLLIN)
        {
            // 调用读回调函数
            eventActivate(evLoop, data->fds[i].fd, ReadEvent);
        }
        if (data->fds[i].revents & POLLOUT)
        {
            // 调用写回调函数
            eventActivate(evLoop, data->fds[i].fd, WriteEvent);
        }
    }
    return 0;
}

static int pollClear(struct EventLoop* evLoop)
{
    struct PollData* data = (struct PollData*)evLoop->dispatcherData;
    free(data);
    return 0;
}
 