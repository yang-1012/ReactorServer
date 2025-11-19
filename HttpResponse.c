#include "HttpResponse.h"

#define ResHeaderSize 16
struct HttpResponse* httpResponseInit() {
    struct HttpResponse* response = (struct HttpResponse*)malloc(sizeof(struct HttpResponse));
    response->headerNum = 0;
    int size = sizeof(struct ResponseHeader)*ResHeaderSize;
    response->headers = (struct ResponseHeader*)malloc(size);
    response->statusCode = Unknown;
        // 初始化数组
    bzero(response->headers, size);
    bzero(response->statusMsg, sizeof(response->statusMsg));
    bzero(response->fileName, sizeof(response->fileName));
    // 函数指针
    response->sendDataFunc = NULL;

    return response;
}