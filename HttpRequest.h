#pragma once
#include <stdio.h>
#include <stdlib.h>

struct RequestHeader {
    // 存放请求头的键值对
    char* key;
    char* value;
};

// 当前的解析状态
enum HttpRequestState {
    ParseReqLine,
    ParseReqHeaders,
    ParseReqBody,
    ParseReqDone
};

// http请求结构体
struct HttpRequest {
    char* method;
    char* url;
    char* version;
    struct RequestHeader* reqHeaders;  // 请求头里可能有若干个键值对
    int reqHeadersNum;
    enum HttpRequestState curState;
};

// 初始化
struct HttpRequest* httpRequestInit();
// 状态重置
void httpRequestReset(struct HttpRequest* req);
void httpRequestResetEx(struct HttpRequest* req);
void httpRequestDestroy(struct HttpRequest* req);