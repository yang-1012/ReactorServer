#include "ChannelMap.h"
#include <stdlib.h>
#include <stdio.h>

struct ChannelMap* channelMapInit(int size) {
    struct ChannekMap* map = (struct ChannelMap*)malloc(sizeof(struct ChannelMap));
    map->size = size;
    // map->list是一个二级指针，相当于数组名，首地址
    map->list = (struct Channel**)malloc(sizeof(struct Channel*) * size);

    return map;
}

void ChannelMapClear(struct ChannelMap* map) {
    if (map != NULL) {
        for (int i = 0; i < map->size; i++) {
            free(map->list[i]);
        }

        free(map->list);
        map->list = NULL;
    }

    map->size = 0;
}

bool makeMapRoom(struct ChannelMap* map, int newSize, int unitSize) {
    if (map->size < newSize) {
        int curSize = map->size;
        while( curSize < newSize ) {
            curSize *= 2;
        }
        /*
         * 函数原型：void *realloc(void *ptr, size_t size);
         * param ptr: 指向一个之前通过 malloc、calloc 或 realloc 分配的内存块的指针。
         * param size: 新的内存块的大小，以字节为单位。
         * return: 成功时返回指向新分配内存块的指针(需强制转换到目标指针类型)，失败时返回 NULL，且原内存块保持不变。
         */
        struct Channel** temp = (struct Channel**)realloc(map->list, sizeof(struct Channel*) * curSize);
        if ( temp == NULL ) {
            return false;
        }
    
        map->list = temp;
        // 这里之所以是curSize - map->size，是因为只需要初始化新增的部分
        memset(&map->list[map->size], 0, (curSize - map->size) * unitSize);
        map->size = curSize;
    }
    return true;
}
