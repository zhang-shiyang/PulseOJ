
if __name__ == "__main__":
    ok = True
    cache = LRUCache(2)
    cache.put(1, 1)
    cache.put(2, 2)
    if cache.get(1) != 1:
        print("未通过用例 1: get(1) 期望 1")
        ok = False
    cache.put(3, 3)
    if cache.get(2) != -1:
        print("未通过用例 2: get(2) 期望 -1 (已淘汰)")
        ok = False
    cache.put(4, 4)
    if cache.get(1) != -1:
        print("未通过用例 3: get(1) 期望 -1 (已淘汰)")
        ok = False
    if cache.get(3) != 3:
        print("未通过用例 4: get(3) 期望 3")
        ok = False
    if cache.get(4) != 4:
        print("未通过用例 5: get(4) 期望 4")
        ok = False
    c1 = LRUCache(1)
    c1.put(2, 10)
    c1.put(2, 20)
    if c1.get(2) != 20:
        print("未通过用例 6: 更新已有 key")
        ok = False
    c1.put(3, 30)
    if c1.get(2) != -1 or c1.get(3) != 30:
        print("未通过用例 7: 容量为 1 淘汰")
        ok = False
    if ok:
        print("通过全部测试用例!")
