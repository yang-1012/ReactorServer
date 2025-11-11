#pragma once
#include <stdbool.h>
#include <string.h>
struct ChannelMap{
    int size;               // 当前ChannelMap的大小
    // struct Channel* list[]; // 存储Channel指针的数组
    struct Channel** list; // 存储Channel指针的数组
};

// 初始化
struct ChannelMap* channelMapInit(int size);
// 清空map
void ChannelMapClear(struct ChannelMap* map);
// 重新分配内存空间
bool makeMapRoom(struct ChannelMap* map, int newSize, int unitSize);