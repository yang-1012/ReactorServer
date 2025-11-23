#pragma once
#include <stdbool.h>
#include <stdlib.h>

typedef int(*handleFunc)(void* arg);        // 定义了一个函数指针

enum FDEvent
{
    TimeOut = 0x01,
    ReadEvent = 0x02,
    WriteEvent = 0x04
};

// Channel 通道，封装了文件描述符和相关的事件及回调函数
struct Channel{
    int fd;                     // 通信的文件描述符
    int events;                 // 事件类型，读or写
    handleFunc readCallback;    // 读回调函数
    handleFunc writeCallback;   // 写回调函数

    // 当时把文件copy过来了，destroy函数是后加的
    handleFunc destoryCallback; // 销毁回调函数 todo:应该是释放掉函数指针
    void* arg;                 // 回调函数传参
};

// 初始化Channel实例
struct Channel* channelInit(int fd, int events, handleFunc readCallback, handleFunc writeCallback, handleFunc destoryCallback, void* data);

// 修改fd的写事件（检测 or 不检测）
void writeEventEnable(struct Channel* channel, bool flag);

// 查看fd的写事件是否被检测
bool isWriteEventEnable(struct Channel* channel);
