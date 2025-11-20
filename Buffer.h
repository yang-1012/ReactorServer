#pragma once
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <stdio.h>
#include <sys/socket.h>

struct Buffer {
    char* data; // 相当于字符数组，用来存放数据
    int readPos;
    int writePos;
    int capacity;
};

// buffer 初始化
struct Buffer* bufferInit(int size);
void bufferDestory(struct Buffer* buffer);

// 扩容
void bufferExtendRoom(struct Buffer* buffer, int size);
// 剩余可写内存
int bufferWriteableSize(struct Buffer* buffer);
// 已读内存
int bufferReadableSize(struct Buffer* buffer);

// 写数据到buffer 1.直接写 2.通过socket接收
int bufferAppendData(struct Buffer* buffer, const char* data, int size);
// 写字符串，本质与上面是一样的，只不过字符串有strlen方法
int bufferAppendString(struct Buffer* buffer, const char* data);
// 通过socket套接字写
int bufferSocketRead(struct Buffer* buffer, int fd);
// 根据\r\n取出一行, 找到其在数据块中的位置, 返回该位置
char* bufferFindCRLF(struct Buffer* buffer);
// 通过socket套接字发送数据
int bufferSendData(struct Buffer* buffer, int socket);