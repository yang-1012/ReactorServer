#include "TcpServer.h"
#include "Channel.h"
#include "ThreadPool.h"
#include <arpa/inet.h>
#include <sys/socket.h>

struct TcpServer* tcpServerInit(unsigned short port, int threadNum) {
    struct TcpServer* tcp = (struct TcpServer*)malloc(sizeof(struct TcpServer));
    tcp->threadNum = threadNum;
    tcp->mainLoop = eventLoopInit();
    tcp->threadPool = threadPoolInit(tcp->mainLoop, threadNum);
    tcp->listener = listenerInit(port);
    return tcp;
}

struct Listener* listenerInit(unsigned short port) {
    struct Listener* listener = (struct Listener*)malloc(sizeof(struct Listener));
    // 1. 创建监听的fd
    int lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd == -1)
    {
        perror("socket");
        return NULL;
    }
    // 2. 设置端口复用
    int opt = 1;
    int ret = setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);
    if (ret == -1)
    {
        perror("setsockopt");
        return NULL;
    }
    // 3. 绑定
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;
    ret = bind(lfd, (struct sockaddr*)&addr, sizeof addr);
    if (ret == -1)
    {
        perror("bind");
        return NULL;
    }
    // 4. 设置监听
    ret = listen(lfd, 128);
    if (ret == -1)
    {
        perror("listen");
        return NULL;
    }
    // 返回fd
    listener->lfd = lfd;
    listener->port = port;
    return listener;
}
// 这是主线程监听套接字的回调函数
int acceptConnection(void* arg) {
    // 就是accept函数，建立和客户端的连接
    struct TcpServer* server = (struct TcpServer*) arg;
    struct sockaddr_in client_name;
    socklen_t client_name_len = sizeof(client_name);
    int cfd = accept(server->listener->lfd, (struct sockaddr*)&client_name, &client_name_len);
    if (cfd == -1)
    {
        perror("accept:");
    }
    printf("Accepted connection from %s:%d\n", inet_ntoa(client_name.sin_addr), ntohs(client_name.sin_port));
    // 从线程池里取出一个子线程的反应堆实例，去处理这个cfd
    struct EventLoop* evLoop = takeWorkerEventLoop(server->threadPool);
    // 后面就是把cfd封装成一个channel，不过是在TcpConnection里处理了
    // 之所以先取子线程反应堆实例，是因为要传给TcpConnection实例
    
    return 0;
}
void tcpServerRun(struct TcpServer* server) {
    /* tcpServer是在主线程里 
       主要干的就是两件事：
       1. 启动线程池
       2. 启动反应堆模型，也就是启动eventLoop */ 
    // 启动线程池
    threadPoolRun(server->threadPool);
    // 启动反应堆模型
    // 将listen fd包装成一个channel实例，添加到eventLoop里，然后启动eventLoop
    struct Channel* channel = ChannelInit(server->listener->lfd, ADD, acceptConnection, NULL, server);
}