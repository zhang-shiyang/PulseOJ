
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [("horse", "ros", 3), ("intention", "execution", 5), ("", "abc", 3), ("same", "same", 0)]
    for idx, (w1, w2, exp) in enumerate(cases, 1):
        if sol.minDistance(w1, w2) != exp:
            print(f"未通过用例 {idx}: {w1} -> {w2}")
            ok = False
    if ok:
        print("通过全部测试用例!")
