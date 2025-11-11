#pragma once

#include "Channel.h"
#include "EventLoop.h"

// Dispatcher 事件分发器，分发给反应堆模型
struct Dispatcher {

    /*成员都是函数指针类型的*/
    // init -- 初始化epoll, poll 或者 select 需要的数据块(DispatcherData)
    void* (*init)();
    // 把文件描述符添加到I/O多路服用模型上
    /*
     * param1:是为了获取待检测的文件描述符
     * param2:是为了获取事件循环体（DiapatcherData），从而获取底层的I/O多路复用模型
     */
    int (*add)(struct Channel* channel, struct EventLoop* evLoop);

    // 删除
    int (*remove)(struct Channel* channel, struct EventLoop* evLoop);
    // 修改
    int (*modify)(struct Channel* channel, struct EventLoop* evLoop); 

    // 事件监测（检测I/O模型上的fd是否有事件发生）
    /* todo:暂时的理解
     * param1:待检测的文件描述符是init初始化的实例，而这个实例就在EventLoop结构体里
     * param2:是因为epoll_wait, poll, select函数都有一个超时时长的参数 
     */
    int (*dispatch)(struct EventLoop* evLoop, int timeout); // 单位: s

    // 清除数据(关闭fd或者释放内存)
    int (*clear)(struct EventLoop* evLoop);
};