#include "TcpConnection.h"
#include "Buffer.h"
#include "Channel.h"
#include "EventLoop.h"

struct TcpConnection* ConnectionInit(int fd, struct EventLoop* evloop) {
    struct TcpConnection* conn = (struct TcpConnection*)malloc(sizeof(struct TcpConnection));
    // 这个是传进来的子反应堆实例
    conn->evLoop = evloop;
    conn->readBuf = bufferInit(10240);
    conn->writeBuf = bufferInit(10240);
    conn->channel = channelInit(fd, ReadEvent, processRead, NULL, NULL);
    sprintf(conn->name, "Connection-%d", fd);
    // 把包装好的channel添加到eventLoop任务队列里
    eventLoopAddTask(conn->evLoop, channel, ADD);
    return conn;
}