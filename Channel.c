#include "Channel.h"

struct Channel* channelInit(int fd, int events, handleFunc readCallback, handleFunc writeCallback, handleFunc destoryCallback, void* arg){
    struct Channel* channel = (struct Channel*)malloc(sizeof(struct Channel));
    channel->fd = fd;
    channel->events = events;
    channel->readCallback = readCallback;
    channel->writeCallback = writeCallback;
    channel->destoryCallback = destoryCallback;
    channel->arg = arg;

    return channel;
}

void writeEventEnable(struct Channel* channel, bool flag){
    if(flag){
        channel->events |= WriteEvent;   // 设置写事件
    } else {
        channel->events &= ~WriteEvent;  // 清除写事件
    }
}

bool isWriteEventEnable(struct Channel* channel){
    return channel->events & WriteEvent;
}