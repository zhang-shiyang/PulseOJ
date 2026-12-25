#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int capacity;
    // 请在此补充字段
} LRUCache;

LRUCache* lRUCacheCreate(int capacity) {
    LRUCache* obj = (LRUCache*)calloc(1, sizeof(LRUCache));
    obj->capacity = capacity;
    return obj;
}

int lRUCacheGet(LRUCache* obj, int key) {
    return -1;
}

void lRUCachePut(LRUCache* obj, int key, int value) {
}

void lRUCacheFree(LRUCache* obj) {
    free(obj);
}
