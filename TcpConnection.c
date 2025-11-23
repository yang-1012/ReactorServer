#include "TcpConnection.h"
#include "Buffer.h"
#include "Channel.h"
#include "EventLoop.h"
#include "HttpRequest.h"
#include "HttpResponse.h"
#include "Log.h"

int processRead(void* arg) {
    struct TcpConnection* conn = (struct TcpConnection*)arg;
    int count = bufferSocketRead(conn->readBuf, conn->channel->fd);
    Debug("接收到的http请求数据: %s", conn->readBuf->data + conn->readBuf->readPos);
    if (count > 0)
    {
        // 读到了数据，就是http请求，解析请求
        int socket = conn->channel->fd;
    #ifdef MSG_SEND_AUTO
        writeEventEnable(conn->channel, true);
        eventLoopAddTask(conn->evLoop, conn->channel, MODIFY);
    #endif
        bool flag = parseHttpRequest(conn->request, conn->readBuf, conn->response, conn->writeBuf, socket);
        if (!flag)
        {
            // 解析失败, 回复一个简单的html
            char* errMsg = "Http/1.1 400 Bad Request\r\n\r\n";
            bufferAppendString(conn->writeBuf, errMsg);
            // 断开连接
        }
        // else
        // {
        //     // 断开连接    
        // }
    }
    // else 
    // {
    //     // 未读到，断开连接
    // }
    // 断开连接的操作整合到此
#ifndef MSG_SEND_AUTO
    // 如果这个 宏 没有被定义，说明使用的是第二种发送方式
    // 加这个判断逻辑，是因为第一种发送方式是等数据全部写入writeBuf里一次性发送
    // 但是上面fd的写事件并没有打开，写回调函数不会被执行，此时断开连接就出问题了
    eventLoopAddTask(conn->evLoop, conn->channel, DELETE);
#endif
    return 0;
}
int processWrite(void* arg) {
    Debug("开始发送数据了(基于写事件发送)....");
    struct TcpConnection* conn = (struct TcpConnection*)arg;
    int count = bufferSendData(conn->writeBuf, conn->channel->fd);
    if (count > 0)
    {
        // 判断数据是否全部被发送出去了
        if (bufferReadableSize(conn->writeBuf) == 0 )
        {
            // 写事件的添加在processRead里的parseHttpRequest之前
            // 不再检测fd的写事件
            writeEventEnable(conn->channel, false);
            // 修改反应堆中的监听选项
            eventLoopAddTask(conn->evLoop, conn->channel, MODIFY);
            // 直接删除树上的节点
            eventLoopAddTask(conn->evLoop, conn->channel, DELETE);
        }
    }
    return 0;
}
struct TcpConnection* ConnectionInit(int fd, struct EventLoop* evloop) {
    struct TcpConnection* conn = (struct TcpConnection*)malloc(sizeof(struct TcpConnection));
    // 这个是传进来的子反应堆实例
    conn->evLoop = evloop;
    conn->readBuf = bufferInit(10240);
    conn->writeBuf = bufferInit(10240);

    // 
    conn->request = httpRequestInit();
    conn->response = httpResponseInit();
    conn->channel = channelInit(fd, ReadEvent, processRead, processWrite, tcpConnectionDestroy, conn);
    sprintf(conn->name, "Connection-%d", fd);
    // 把包装好的channel添加到eventLoop任务队列里
    eventLoopAddTask(conn->evLoop, conn->channel, ADD);
    Debug("和客户端建立连接, threadName: %s, threadID:%s, connName: %s",
    evloop->threadName, evloop->threadID, conn->name);
    return conn;
}

int tcpConnectionDestroy(void* arg)
{
    struct TcpConnection* conn = (struct TcpConnection*)arg;
    if (conn != NULL)
    {
        if (conn->readBuf && bufferReadableSize(conn->readBuf) == 0 &&
            conn->writeBuf && bufferReadableSize(conn->writeBuf) == 0)
        {
            destoryChannel(conn->evLoop, conn->channel);
            bufferDestory(conn->readBuf);
            bufferDestory(conn->writeBuf);
            httpRequestDestroy(conn->request);
            httpResponseDestroy(conn->response);
            free(conn);
        }
    }
    Debug("连接断开, 释放资源, gameover, connName: %s", conn->name);
    return 0;
}