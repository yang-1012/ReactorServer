#pragma once
#include <stdlib.h>
#include <string.h>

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