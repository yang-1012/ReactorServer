#define _GNU_SOURCE
#include "HttpRequest.h"
#include "Buffer.h"
#include <dirent.h>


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

bool parseHttpRequest(struct HttpRequest* request, struct Buffer* readBuf, struct HttpResponse* response, struct Buffer* sendBuf, int socket) {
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
            processHttpRequest(request, response);
            // 2. 组织响应数据并发送给客户端
            // 此刻才是真正的发送数据，下面的processHttpRequest只是组织数据
            httpResponsePrepareMsg(response, sendBuf, socket);
        }
    }
    request->curState = ParseReqLine;   // 状态还原, 保证还能继续处理第二条及以后的请求
    return flag;
}

void sendFile(const char* fileName, struct Buffer* sendBuf, int cfd)
{
    // 1. 打开文件
    int fd = open(fileName, O_RDONLY);
    assert(fd > 0);
//  使用第一种方案，是因为要把文件写到sendBuf里，第二种是未经读取，直接把文件发送了
#if 1 
    while (1)
    {
        char buf[1024];
        int len = read(fd, buf, sizeof buf);
        if (len > 0)
        {
            // send(cfd, buf, len, 0);
            // 之所以不用bufferAppendString，是因为函数内部调用了strlen方法，会有'\0s'
            bufferAppendData(sendBuf, buf, len);
        #ifndef MSG_SEND_AUTO
            bufferSendData(sendBuf, cfd);
        #endif
            usleep(10); // 这非常重要
        }
        else if (len == 0)
        {
            break;
        }
        else
        {
            close(cfd);
            perror("read");
        }
    }
#else
    off_t offset = 0;
    /*
     * 函数原型：off_t lseek(int fd, off_t offset, int whence);
     * 作用：用于移动或查询文件的位置指针
     * param1：文件描述符，表示要操作的文件
     * param2: 偏移量，表示要移动的位置，可以是正数（
     * param3: 基准位置
     *      SEEK_SET: 文件开头
     *      SEEK_CUR: 当前位置
     *      SEEK_END: 文件结尾
     * */

    /* 文件刚打开时，文件指针在文件开头，
     * 现在偏移量为0，基准位置是文件末尾，就是把文件指针移到文件末尾，就是问价大小了*/
    int size = lseek(fd, 0, SEEK_END);
    /* 之所以再把文件指针移到文件开头，是因为文件描述符fd会维护文件的状态，
     * 通过文件描述符可以访问到内核中为该打开文件维护的状态信息*/
    lseek(fd, 0, SEEK_SET);
    while (offset < size)
    {
        int ret = sendfile(cfd, fd, &offset, size - offset);
        printf("ret value: %d\n", ret);
        if (ret == -1 && errno == EAGAIN)
        {
            printf("没数据...\n");
        }
    }
#endif
    close(fd);

}

// 提前声明定义，后续使用
void sendDir(const char* dirName, struct Buffer* sendBuf, int cfd);
bool processHttpRequest(struct HttpRequest* request, struct HttpResponse* response) {
    // 基于get的http请求

    /* strcasecmp：不区分大小写的字符串比较 */
    if (strcasecmp(request->method, "get") != 0)
    {
        return -1;
    }
    decodeMsg(request->url, request->url);
    // 处理客户端请求的静态资源(目录或者文件)
    char* file = NULL;
    if (strcmp(request->url, "/") == 0)
    {
        /* 这个地方有点危险 */
        file = "./";
    }
    else
    {
        // 跳过URL路径中的第一个字符（即斜杠"/"），从而获得资源文件的相对路径
        file = request->url + 1;
    }
    // 获取文件属性
    struct stat st;
    /*
     * st.st_mode: 文件的类型和权限（如是否为目录、普通文件、可执行文件等）
     * st.st_size: 文件的大小（字节）
     * st.st_mtime: 文件的最后修改时间
     */
    int ret = stat(file, &st);
    if (ret == -1)
    {
        // 文件不存在 -- 回复404
        // TODO
        // sendHeadMsg(cfd, 404, "Not Found", getFileType(".html"), -1);
        // sendFile("404.html", cfd);
        strcpy(response->fileName, "404.html");
        response->statusCode = NotFound;
        strcpy(response->statusMsg, "NotFound");
        // 添加响应头
        httpResponseAddHeader(response, "Content-type", getFileType(".html"));
        response->sendDataFunc = sendFile;
        return 0;
    }
    // 判断文件类型
    strcpy(response->fileName, file);
    response->statusCode = OK;
    strcpy(response->statusMsg, "OK");
    if (S_ISDIR(st.st_mode))
    {
        /*目录*/
        // 把这个目录中的内容发送给客户端
        // sendHeadMsg(cfd, 200, "OK", getFileType(".html"), -1);
        // sendDir(file, cfd);
        // 添加响应头
        httpResponseAddHeader(response, "Content-type", getFileType(".html"));
        response->sendDataFunc = sendDir;
    }
    else
    {
        // 把文件的内容发送给客户端
        // sendHeadMsg(cfd, 200, "OK", getFileType(file), st.st_size);
        // sendFile(file, cfd);
        // 添加响应头
        char tmp[12] = { 0 };
        sprintf(tmp, "%ld", st.st_size);
        httpResponseAddHeader(response, "Content-type", getFileType(file));
        httpResponseAddHeader(response, "Content-length", tmp);
        response->sendDataFunc = sendFile;
    }
    return false;
}

// 将字符转换为整形数
int hexToDec(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;

    return 0;
}

// 解码
// to 存储解码之后的数据, 传出参数, from被解码的数据, 传入参数
void decodeMsg(char* to, char* from)
{
    for (; *from != '\0'; ++to, ++from)
    {
        // isxdigit -> 判断字符是不是16进制格式, 取值在 0-f
        // Linux%E5%86%85%E6%A0%B8.jpg
        /* 每一次进入循环体时，from 的值已经变了，它不再是原始字符串的开头
         * from[1] == *(from+1)*/
        if (from[0] == '%' && isxdigit(from[1]) && isxdigit(from[2]))
        {
            // 将16进制的数 -> 十进制 将这个数值赋值给了字符 int -> char
            // B2 == 178
            // 将3个字符, 变成了一个字符, 这个字符就是原始数据
            *to = hexToDec(from[1]) * 16 + hexToDec(from[2]);

            // 跳过 from[1] 和 from[2] 因此在当前循环中已经处理过了
            from += 2;
        }
        else
        {
            // 字符拷贝, 赋值
            *to = *from;
        }

    }
    *to = '\0';
}

const char* getFileType(const char* name)
{
    // a.jpg a.mp4 a.html
    // 自右向左查找‘.’字符, 如不存在返回NULL
    const char* dot = strrchr(name, '.');
    if (dot == NULL)
        return "text/plain; charset=utf-8";	// 纯文本
    /* strcmp （区分大小写）比较的是 两个以 '\0' 结尾的字符串 的内容
     * dot 虽然指向的是字符串中间的一个字符（.），
       但从这个位置起，它后面的部分恰好构成了一个新的合法字符串，
       所以 strcmp(dot, ".html") 是完全合法的。*/
    if (strcmp(dot, ".html") == 0 || strcmp(dot, ".htm") == 0)
        return "text/html; charset=utf-8";
    if (strcmp(dot, ".jpg") == 0 || strcmp(dot, ".jpeg") == 0)
        return "image/jpeg";
    if (strcmp(dot, ".gif") == 0)
        return "image/gif";
    if (strcmp(dot, ".png") == 0)
        return "image/png";
    if (strcmp(dot, ".css") == 0)
        return "text/css";
    if (strcmp(dot, ".au") == 0)
        return "audio/basic";
    if (strcmp(dot, ".wav") == 0)
        return "audio/wav";
    if (strcmp(dot, ".avi") == 0)
        return "video/x-msvideo";
    if (strcmp(dot, ".mov") == 0 || strcmp(dot, ".qt") == 0)
        return "video/quicktime";
    if (strcmp(dot, ".mpeg") == 0 || strcmp(dot, ".mpe") == 0)
        return "video/mpeg";
    if (strcmp(dot, ".vrml") == 0 || strcmp(dot, ".wrl") == 0)
        return "model/vrml";
    if (strcmp(dot, ".midi") == 0 || strcmp(dot, ".mid") == 0)
        return "audio/midi";
    if (strcmp(dot, ".mp3") == 0)
        return "audio/mpeg";
    if (strcmp(dot, ".ogg") == 0)
        return "application/ogg";
    if (strcmp(dot, ".pac") == 0)
        return "application/x-ns-proxy-autoconfig";

    return "text/plain; charset=utf-8";
}

void sendDir(const char* dirName, struct Buffer* sendBuf, int cfd)
{
    char buf[4096] = { 0 };
    sprintf(buf, "<html><head><title>%s</title></head><body><table>", dirName);
    struct dirent** namelist;
    int num = scandir(dirName, &namelist, NULL, alphasort);
    for (int i = 0; i < num; ++i)
    {
        // 取出文件名 namelist 指向的是一个指针数组 struct dirent* tmp[]
        char* name = namelist[i]->d_name;
        struct stat st;
        char subPath[1024] = { 0 };
        sprintf(subPath, "%s/%s", dirName, name);
        stat(subPath, &st);
        if (S_ISDIR(st.st_mode))
        {
            // a标签 <a href="">name</a>
            sprintf(buf + strlen(buf), 
                "<tr><td><a href=\"%s/\">%s</a></td><td>%ld</td></tr>", 
                name, name, st.st_size);
        }
        else
        {
            sprintf(buf + strlen(buf),
                "<tr><td><a href=\"%s\">%s</a></td><td>%ld</td></tr>",
                name, name, st.st_size);
        }
        // send(cfd, buf, strlen(buf), 0);
        bufferAppendString(sendBuf, buf);
#ifndef MSG_SEND_AUTO
        bufferSendData(sendBuf, cfd);
#endif
        memset(buf, 0, sizeof(buf));
        free(namelist[i]);
    }
    sprintf(buf, "</table></body></html>");
    // send(cfd, buf, strlen(buf), 0);
    bufferAppendString(sendBuf, buf);
#ifndef MSG_SEND_AUTO
    bufferSendData(sendBuf, cfd);
#endif
    free(namelist);
}



