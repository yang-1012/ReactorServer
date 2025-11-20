#include "TcpConnection.h"
#include "Buffer.h"
#include "Channel.h"
#include "EventLoop.h"
#include "HttpRequest.h"
#include "HttpResponse.h"

int processRead(void* arg) {
    struct TcpConnection* conn = (struct TcpConnection*)arg;
    int count = bufferSocketRead(conn->readBuf, conn->channel->fd);
    if (count > 0)
    {
        // 读到了数据，就是http请求，解析请求
        int socket = conn->channel->fd;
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
    eventLoopAddTask(conn->evLoop, conn->channel, DELETE);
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
    conn->channel = channelInit(fd, ReadEvent, processRead, NULL, conn);
    sprintf(conn->name, "Connection-%d", fd);
    // 把包装好的channel添加到eventLoop任务队列里
    eventLoopAddTask(conn->evLoop, conn->channel, ADD);
    return conn;
}