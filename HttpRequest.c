#define _GNU_SOURCE
#include "HttpRequest.h"
#include "Buffer.h"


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

enum HttpRequestState httpRequestState(struct HttpRequest* request) {
    return request->curState;
}

void httpRequestAddHeader(struct HttpRequest* request, const char* key, const char* value) {
    // request->reqHeaders是数组首地址，存放的是键值对的地址，而不是内容，所以才会在，解析请求头函数里开辟内存
    request->reqHeaders[request->reqHeadersNum].key = (char*)key;    
    request->reqHeaders[request->reqHeadersNum].value = (char*)value;
    request->reqHeadersNum++;
}

char* httpRequestGetHeader(struct HttpRequest* request, const char* key) {
    if (request != NULL)
    {
        for (int i = 0; i < request->reqHeadersNum; ++i)
        {
            if (strncasecmp(request->reqHeaders[i].key, key, strlen(key)) == 0)
            {
                return request->reqHeaders[i].value;
            }
        }
    }
    return NULL;
}

char* splitRequestLine(const char* start, const char* end, char* sub, char** ptr){
    // 如果是协议版本号，就不用memmem这一步
    char* space = (char*)end;
    if (sub != NULL)
    {
        space = memmem(start, end - start, sub, strlen(sub));
        assert(space != NULL);
    }
    int size = space - start;
    // 这里不会造成内存泄漏
    // 因为tmp是局部变量，存放在栈区，后面解指针=tmp,free(*ptr)时也就把对应的堆内存释放掉了
    char* tmp = (char*)malloc(size + 1); // 加1是为了存"\0"
    strncpy(tmp, start, size);
    tmp[size] = '\0';
    *ptr = tmp;
    // 这里return是为了得到下一步解析的起始地址
    return space + 1;
}
bool parseHttpRequestLine(struct HttpRequest* request, struct Buffer* readBuf) {
    // 读出请求行，保存请求行为地址
    char* end = bufferFindCRLF(readBuf);
    // 保存字符串起始地址
    char* start = readBuf->data + readBuf->readPos;
    // 请求行总长度
    int lineSize = end - start; 
    if (lineSize)
    {
        start = splitRequestLine(start, end, " ", &request->method);
        start = splitRequestLine(start, end, " ", &request->url);
        splitRequestLine(start, end, NULL, &request->version);
    #if 0
        // get /xxx/xx.txt http/1.1
        // 请求方式
        char* space = memmem(start, lineSize, " ", 1);
        assert(space != NULL);
        int methodSize = space - start;
        request->method = (char*)malloc(methodSize + 1); // 加1是为了存"\0"
        strncpy(request->method, start, methodSize);
        request->method[methodSize] = '\0';

        // 请求的静态资源路径
        start = space + 1;   //指到'\'
        lineSize = end - start;
        space = memmem(start, lineSize, " ", 1);
        assert(space != NULL);
        int urlSize = space - start;
        request->url = (char*)malloc(urlSize + 1); 
        strncpy(request->url, start, urlSize);
        request->url[urlSize] = '\0';

        // http协议版本号
        start = space + 1;
        request->version = (char*)malloc(end - start + 1);
        strncpy(request->version, start, end - start);
        request->version[end - start] = '\0';
    #endif
        
        // 为解析请求头做准备
        readBuf->readPos += lineSize;   // 第一行已经处理完了，移动指针
        readBuf->readPos += 2;          // +2是为了处理\r\n
        // 修改当前处理状态
        request->curState = ParseReqHeaders;  // 该解析请求头了
        return true;
    }
    return false;
}

bool parseHttpRequestHeader(struct HttpRequest* request, struct Buffer* readBuf) {
    char* end = bufferFindCRLF(readBuf);
    if (end != NULL)
    {
        char* start = readBuf->data + readBuf->readPos;
        int lineSize = end - start;
        // middle指向 -> ":"
        char* middle = memmem(start, lineSize, ": ", 2);
        if (middle != NULL)
        {
            char* key = (char*)malloc(middle - start +1);
            strncpy(key, start, middle-start);
            key[middle-start] = '\0';
            
            // 减去2，是减去 ：和 一个空格
            char* value = (char*)malloc(end - middle - 2 + 1);
            strncpy(value, middle+2, end - middle - 2);
            value[end - middle - 2] = '\0';

            httpRequestAddHeader(request, key, value);
            // 移动读数据的位置
            readBuf->readPos += lineSize;
            readBuf->readPos += 2;
        }
        else 
        {
            // 请求头被解析完了, 跳过空行
            readBuf->readPos += 2;
            // 修改解析状态
            // 忽略 post 请求, 按照 get 请求处理
            request->curState = ParseReqDone;
        }
        return true;
    }
     
    return false;
}

bool parseHttpRequest(struct HttpRequest* request, struct Buffer* readBuf) {
    bool flag = false;
    while (request->curState != ParseReqDone)
    {
        switch(request->curState)
        {
        case ParseReqLine:
            flag = parseHttpRequestLine(request, readBuf);
            break;
        case ParseReqHeaders:
            flag = parseHttpRequestHeader(request, readBuf);
            break;
        case ParseReqBody:
            break;
        default:
            break;
        }
        if (!flag)
        {
            return flag;
        }
        // 判断是否解析完毕了, 如果完毕了, 需要准备回复的数据
        if (request->curState == ParseReqDone)
        {
            // 1. 根据解析出的原始数据, 对客户端的请求做出处理
            
            // 2. 组织响应数据并发送给客户端
            
        }
    }
    request->curState = ParseReqLine;   // 状态还原, 保证还能继续处理第二条及以后的请求
    return flag;
}