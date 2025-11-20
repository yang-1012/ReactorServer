#define _GNU_SOURCE
#include "Buffer.h"
#include <unistd.h>
struct Buffer* bufferInit(int size) {
    struct Buffer* buffer = (struct Buffer*)malloc(sizeof(struct Buffer));
    if (buffer)
    {
    
        buffer->data = (char*)malloc(size);
        buffer->capacity = size;
        buffer->readPos = 0;
        buffer->writePos = 0;
    }

    return buffer;
} 

void bufferDestory(struct Buffer* buffer) {
    if (buffer)
    {
        if (buffer->data != NULL)
        {
            free(buffer->data);
        }
    }
    free(buffer);
}

int bufferWriteableSize(struct Buffer* buffer) {
    return buffer->capacity - buffer->writePos;
}

// readable就是未读
int bufferReadableSize(struct Buffer* buffer) {
    return buffer->writePos - buffer->readPos;
}

// 扩容
void bufferExtendRoom(struct Buffer* buffer, int size) {
    // 这里的size是在原有基础上想要增加的容量大小
    //1.内存够用，不需要扩容
    if (bufferWriteableSize(buffer) >= size)
    {
        return;
    }
    //2.已读的内容+未写的内存够用，不需要扩容
    // 剩余的可写内存+已读的内存 > size
    else if ((buffer->readPos + bufferWriteableSize(buffer)) >= size)
    {
        // 得到可读的内存大小
        int readable = bufferReadableSize(buffer);
        // 移动可读内容起始位置
        /* 
          param1:目标地址指针
          param2:起始位置指针
          param3:数据大小
         */
        memcpy(buffer->data, buffer->data + buffer->readPos, readable);
        // 更新位置
        buffer->readPos = 0;
        buffer->writePos = readable;

    }
    //3.内存不够用，扩容
    else 
    {
        void* temp = realloc(buffer->data, buffer->capacity + size);
        if (temp == NULL)
        {
            // 扩容失败
            printf("bufferExtendRoom: Extending room failed\n");
            return;
        }
        memset(temp + buffer->capacity, 0, size);
        buffer->data = temp;
        buffer->capacity += size;
    }
}

int bufferAppendData(struct Buffer* buffer, const char* data, int size) {
    if (buffer == NULL || data == NULL || size <=0)
    {
        printf("bufferAppendData: append data error, check input parameter\n");
        return -1;
    }
    // 扩容（关于是否需要扩容的判断逻辑已经在bufferExtendRoom里了）
    bufferExtendRoom(buffer, size);
    // 直接写，就是内存拷贝
    memcpy(buffer->data+buffer->writePos, data, size);
    // 移动buffer可写位置
    buffer->writePos += size; 
    return 0;
}

int bufferAppendString(struct Buffer* buffer, const char* data) {
    int size = strlen(data);
    int ret = bufferAppendData(buffer, data, size);
    return ret;
}

int bufferSocketRead(struct Buffer* buffer, int fd) {
    // 接收数据的三个函数
    // read / recv / readv
    struct iovec vec[2];  // 定义一个iovec结构体数组，包含2个iovec结构体
    // 初始化iovec
    /* 第一块儿接收地址就用buffer的 */
    vec[0].iov_base = buffer->data + buffer->writePos;
    int writeable = bufferWriteableSize(buffer);
    vec[0].iov_len = writeable;
    /* 第二块儿用新开辟的堆内存 */
    char* tmpbuf = (char*)malloc(40960);   // 40k空间
    vec[1].iov_base = tmpbuf;
    vec[1].iov_len  = 40960;
    
    int result = readv(fd, vec, 2);
    if (result == -1)
    {
        perror("bufferSocketRead: readv");
    }
    else if (result <= writeable)
    {
        buffer->writePos += result; 
    }
    else {
        buffer->writePos = buffer->capacity;
        // 11-13-20：27就应该把tmpbuf，传进来，误以为是vec了
        bufferAppendData(buffer, tmpbuf, result - writeable);
    }
    free(tmpbuf); // 注意不要写成free(vec)了
    return 0;
}

char* bufferFindCRLF(struct Buffer* buffer) {
        // strstr --> 大字符串中匹配子字符串(遇到\0结束) char *strstr(const char *haystack, const char *needle);
    // memmem --> 大数据块中匹配子数据块(需要指定数据块大小)
    // void *memmem(const void *haystack, size_t haystacklen,
    //      const void* needle, size_t needlelen);
    char* ptr = memmem(buffer->data + buffer->readPos, bufferReadableSize(buffer), "\r\n", 2);
    return ptr;
}

int bufferSendData(struct Buffer* buffer, int socket) {
    // 判断是否有数据可写
    int readable = bufferReadableSize(buffer);
    if (readable > 0)
    {
        int count = send(socket, buffer->data + buffer->readPos, readable, 0);
        if (count > 0)
        {
            buffer->readPos += count;
            usleep(1);
        }
        return count;
    }
    return 0;
}