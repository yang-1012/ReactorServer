#pragma once
#include "Dispatcher.h"
#include "ChannelMap.h"
#include <pthread.h>
#include <assert.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// 在EventLoop.h声明 EpollDispatcher 实例,这样在源文件中就可以使用该实例（poll,select类似）
extern struct Dispatcher EpollDispatcher;
extern struct Dispatcher PollDisoatcher;
extern struct Dispatcher SelectDispatcher;

// 处理该节点中的channel的方式
enum ElemType{ADD, DELETE, MODIFY};

// 定义任务队列的节点
struct ChannelElement {
    int type; // channel对应的fd的事件类型
    struct Channel* channel;  // 对应上面的三种I/O模型
    struct ChannelElement* next; // 链表的下一个节点指针
};

struct EventLoop {

    bool isQuit;
    struct Dispatcher* dispatcher;  // 事件分发器实例
    void* dispatcherData; // 指向 Dispatcher 相关的数据块（epoll poll select用到的结构体，所以是void*）

    // 任务队列 (是一个链表)
    struct ChannelElement* head;
    struct ChannelElement* tail;

    // map
    struct ChannelMap* channelMap;
    // 线线程id, name, mutex
    pthread_t threadID;
    char threadName[32];
    pthread_mutex_t mutex;

    int socketPair[2];  // 存储本地通信的fd 通过socketpair 初始化
};

// 初始化
struct EventLoop* eventLoopInit(); // 主线程的EventLoop
struct EventLoop* eventLoopInitEx(const char* threadName); // 子线程里的

// 启动反应堆模型
int eventLoopRun(struct EventLoop* evLoop);

// 处理激活的文件fd
int eventActivate(struct EventLoop* evLoop, int fd, int event);

// 添加任务到任务队列
int eventLoopAddTask(struct EventLoop* evLoop, struct Channel* channel, int type);

// 子线程处理任务队列
int eventLoopProcessTask(struct EventLoop* evLoop);

// 任务队列中的节点分发给dispatcher(就是epoll的上树)
int eventLoopAdd(struct EventLoop* evLoop, struct Channel* channel);
int eventLoopRemove(struct EventLoop* evLoop, struct Channel* channel);
int eventLoopModify(struct EventLoop* evLoop, struct Channel* channel);

// 释放channel
int destoryChannel(struct EventLoop* evLoop, struct Channel* channel);