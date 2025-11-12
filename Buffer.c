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