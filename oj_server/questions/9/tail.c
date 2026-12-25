
int main(void) {
    bool ok = true;
    {
        LRUCache* cache = lRUCacheCreate(2);
        lRUCachePut(cache, 1, 1);
        lRUCachePut(cache, 2, 2);
        if (lRUCacheGet(cache, 1) != 1) { printf("未通过用例 1: get(1) 期望 1\n"); ok = false; }
        lRUCachePut(cache, 3, 3);
        if (lRUCacheGet(cache, 2) != -1) { printf("未通过用例 2: get(2) 期望 -1\n"); ok = false; }
        lRUCachePut(cache, 4, 4);
        if (lRUCacheGet(cache, 1) != -1) { printf("未通过用例 3: get(1) 期望 -1\n"); ok = false; }
        if (lRUCacheGet(cache, 3) != 3) { printf("未通过用例 4: get(3) 期望 3\n"); ok = false; }
        if (lRUCacheGet(cache, 4) != 4) { printf("未通过用例 5: get(4) 期望 4\n"); ok = false; }
        lRUCacheFree(cache);
    }
    {
        LRUCache* cache = lRUCacheCreate(1);
        lRUCachePut(cache, 2, 10);
        lRUCachePut(cache, 2, 20);
        if (lRUCacheGet(cache, 2) != 20) { printf("未通过用例 6: 更新已有 key\n"); ok = false; }
        lRUCachePut(cache, 3, 30);
        if (lRUCacheGet(cache, 2) != -1 || lRUCacheGet(cache, 3) != 30) { printf("未通过用例 7: 容量为 1 淘汰\n"); ok = false; }
        lRUCacheFree(cache);
    }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
