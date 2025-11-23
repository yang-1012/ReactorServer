#include "Dispatcher.h"
#include <sys/epoll.h>

#define MAX 520
// 这个结构体是epoll_wait函数需要的
struct EpollData {
    int epfd;  // epoll实例的文件描述符
    struct epoll_event* events;
};

// 实现 Dispatcher 结构体的各个函数(这是声明函数)
// 加上 static 限定符，表示这些函数的作用域仅是本文件
static void* epollInit();
static int epollAdd(struct Channel* channel, struct EventLoop* evLoop);
static int epollRemove(struct Channel* channel, struct EventLoop* evLoop);
static int epollModify(struct Channel* channel, struct EventLoop* evLoop);
static int epollDispatch(struct EventLoop* evLoop, int timeout); // 单位: s
static int epollClear(struct EventLoop* evLoop);
// 这个函数是为了简化epollAdd, epollRemove, epollModify的代码，通过option参数来区分操作类型
static int epollCtl(struct Channel* channel, struct EventLoop* evLoop, int op); 

/* .字段名 = 函数名 : 初始化成员函数指针 
struct Dispatcher EpollDispatcher = {
    .init = epollInit,
    .add = epollAdd,
    .remove = epollRemove,
    .modify = epollModify,
    .dispatch = epollDispatch,
    .clear = epollClear
};
*/
// 另一种初始化方式，但必须要按顺序
struct Dispatcher EpollDispatcher = {
    epollInit,
    epollAdd,
    epollRemove,
    epollModify,
    epollDispatch,
    epollClear
};

// 实现各个函数
static void* epollInit() {
    struct EpollData* data = (struct EpollData*)malloc(sizeof(struct EpollData));
    data->epfd = epoll_create(10);
    if (data->epfd == -1) {
        perror("epoll_create");
    }
    // calloc 相当于 malloc + memset 0
    data->events = (struct epoll_event*)calloc(MAX, sizeof(struct epoll_event));
    return data;

}


static int epollCtl(struct Channel* channel, struct EventLoop* evLoop, int op) {

    struct EpollData* data = (struct EpollData*)evLoop->dispatcherData; // 把void* 转为 EpollData*
    struct epoll_event ev;
    ev.data.fd = channel->fd; // 把channel指针放到epoll_event的data成员中
    int events = 0;
    if (channel->events & ReadEvent) 
        events |= EPOLLIN;
    
    if (channel->events & WriteEvent) 
        events |= EPOLLOUT;
    ev.events = events;

    // 调用epoll_ctl添加文件描述符到epoll实例中
    int ret = epoll_ctl(data->epfd, op, channel->fd, &ev);
    return ret;
}


/*
 * channel: 要操作的通道,包含要操作的文件描述符以及读写
 * evLoop: 事件循环对象，包含epollDispatcher
 */
static int epollAdd(struct Channel* channel, struct EventLoop* evLoop) {
    
    int ret = epollCtl(channel, evLoop, EPOLL_CTL_ADD);
    if (ret == -1) {
        perror("epoll_ctl: add");
    }
    return ret;

}

static int epollRemove(struct Channel* channel, struct EventLoop* evLoop) {
    
    int ret = epollCtl(channel, evLoop, EPOLL_CTL_DEL);
    if (ret == -1) {
        perror("epoll_ctl: DEL");
    }
    // 通过 channel 释放对应的 TcpConnection 资源
    channel->destoryCallback(channel->arg);
    return ret;

}

static int epollModify(struct Channel* channel, struct EventLoop* evLoop) {

    int ret = epollCtl(channel, evLoop, EPOLL_CTL_MOD);
    if (ret == -1) {
        perror("epoll_ctl: MOD");
    }
    return ret;

}

static int epollDispatch(struct EventLoop* evLoop, int timeout) { 

    struct EpollData* data = (struct EpollData*)evLoop->dispatcherData;
    int count = epoll_wait(data->epfd, data->events, MAX, timeout * 1000); // 转换成毫秒
    for (int i = 0; i < count; i++) {
        int fd = data->events[i].data.fd;
        int events = data->events[i].events;
        
        if (events & EPOLLERR || events & EPOLLHUP) {
            // 错误处理 (客户端是否断开连接)
            // 删除fd
            // epollRemove(Channel, evLoop);
            continue;
        }

        if ( events & EPOLLIN) {
            // 读事件处理
            // 调用对应的读回调函数
            // 这里需要获取Channel实例，可以通过某种方式存储Channel实例与fd的映射关系
            eventActivate(evLoop, fd, ReadEvent);
            
        }

        if (events & EPOLLOUT) {
            // 写事件处理
            // 调用对应的写回调函数
            // 这里需要获取Channel实例，可以通过某种方式存储Channel实例与fd的映射关系
            eventActivate(evLoop, fd, WriteEvent);
        }
    }
    return 0;
}

static int epollClear(struct EventLoop* evLoop) {
    struct EpollData* data = (struct EpollData*)evLoop->dispatcherData;
    free(data->events);
    close(data->epfd);
    free(data);
    return 0;
}