#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    {
        LRUCache cache(2);
        cache.put(1, 1);
        cache.put(2, 2);
        if (cache.get(1) != 1) { cout << "未通过用例 1: get(1) 期望 1" << endl; ok = false; }
        cache.put(3, 3);
        if (cache.get(2) != -1) { cout << "未通过用例 2: get(2) 期望 -1 (已淘汰)" << endl; ok = false; }
        cache.put(4, 4);
        if (cache.get(1) != -1) { cout << "未通过用例 3: get(1) 期望 -1 (已淘汰)" << endl; ok = false; }
        if (cache.get(3) != 3) { cout << "未通过用例 4: get(3) 期望 3" << endl; ok = false; }
        if (cache.get(4) != 4) { cout << "未通过用例 5: get(4) 期望 4" << endl; ok = false; }
    }
    {
        LRUCache cache(1);
        cache.put(2, 10);
        cache.put(2, 20);
        if (cache.get(2) != 20) { cout << "未通过用例 6: 更新已有 key" << endl; ok = false; }
        cache.put(3, 30);
        if (cache.get(2) != -1 || cache.get(3) != 30) { cout << "未通过用例 7: 容量为 1 淘汰" << endl; ok = false; }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
