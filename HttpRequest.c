#include "HttpRequest.h"


#define HeaderSize 12
struct HttpRequest* httpRequestInit() {
    struct HttpRequest* request = (struct HttpRequest*)malloc(sizeof(struct HttpRequest));
    httpRequestReset(request);
    request->reqHeaders = (struct RequestHeader*)malloc(sizeof(struct RequestHeader)*HeaderSize);
    return request;
}

void httpRequestReset(struct HttpRequest* req) {
    req->curState = ParseReqLine;
    req->method = NULL;
    req->url = NULL;
    req->version = NULL;
    req->reqHeadersNum = 0;
}

void httpRequestResetEx(struct HttpRequest* req) {
    // 这是为了循环利用堆内存，在处理完一对键值之后
    free(req->method);
    free(req->url);
    free(req->version);
    // 数组地址不为空
    if (req->reqHeaders != NULL )
    {
        for (int i = 0; i < req->reqHeadersNum; ++i)
        {
            // 数组中的元素也是指向堆区的指针
            free(req->reqHeaders->key);
            free(req->reqHeaders->value);
        }
        free(req->reqHeaders);
    }
    httpRequestReset(req);
}

void httpRequestDestroy(struct HttpRequest* req) {
    if (req != NULL)
    {
        httpRequestResetEx(req);
        free(req);
    }
}