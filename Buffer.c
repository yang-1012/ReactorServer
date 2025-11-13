#include "Buffer.h"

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
            return;
        }
        memset(temp + buffer->capacity, 0, size);
        buffer->data = temp;
        buffer->capacity += size;
    }
}