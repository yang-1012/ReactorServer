#pragma once
#include "EventLoop.h"
#include "Buffer.h"
#include "Channel.h"
#include "HttpRequest.h"
#include "HttpResponse.h"

#define MSG_SEND_AUTO

struct TcpConnection {
    struct EventLoop* evLoop;
    struct Channel* channel;
    struct Buffer* readBuf;
    struct Buffer* writeBuf;
    char name[32];
    // Http协议处理
    struct HttpRequest* request;
    struct HttpResponse* response;
};

struct TcpConnection* ConnectionInit(int fd, struct EventLoop* evloop);
int tcpConnectionDestroy(void* arg);