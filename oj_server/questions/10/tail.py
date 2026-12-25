
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [
        ([0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1], 6),
        ([4, 2, 0, 3, 2, 5], 9),
        ([1, 2, 3, 4], 0),
        ([], 0),
    ]
    for idx, (h, exp) in enumerate(cases, 1):
        if sol.trap(list(h)) != exp:
            print(f"未通过用例 {idx}: 期望 {exp}")
            ok = False
    if ok:
        print("通过全部测试用例!")
