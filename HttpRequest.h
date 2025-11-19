#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <stdbool.h>
#include "Buffer.h"
#include <assert.h>
#include <sys/stat.h>
#include <ctype.h>
#include "HttpResponse.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/sendfile.h>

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
// 获取处理状态
enum HttpRequestState httpRequestState(struct HttpRequest* request);
// 添加请求头
void httpRequestAddHeader(struct HttpRequest* request, const char* key, const char* value);
// 根据key得到请求头的value
char* httpRequestGetHeader(struct HttpRequest* request, const char* key);
// 解析请求行
bool parseHttpRequestLine(struct HttpRequest* request, struct Buffer* readBuf);
// 解析请求头
bool parseHttpRequestHeader(struct HttpRequest* request, struct Buffer* readBuf);
// 解析http请求协议
bool parseHttpRequest(struct HttpRequest* request, struct Buffer* readBuf,
struct HttpResponse* response, struct Buffer* sendBuf, int socket);
// 处理http请求协议
bool processHttpRequest(struct HttpRequest* request, struct HttpResponse* response);
// 解码字符串
void decodeMsg(char* to, char* from);
const char* getFileType(const char* name);