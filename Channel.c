#include "Channel.h"

struct Channel* ChannelInit(int fd, int events, handleFunc readCallback, handleFunc writeCallback, void* arg){
    struct Channel* channel = (struct Channel*)malloc(sizeof(struct Channel));
    channel->fd = fd;
    channel->events = events;
    channel->readCallback = readCallback;
    channel->writeCallback = writeCallback;
    channel->arg = arg;

    return channel;
}

void writeEventEnable(struct Channel* channel, bool flag){
    if(flag){
        channel->events |= WRITE_EVENT;   // 设置写事件
    } else {
        channel->events &= ~WRITE_EVENT;  // 清除写事件
    }
}

bool isWriteEventEnable(struct Channel* channel){
    return channel->events & WRITE_EVENT;
}