
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [
        ([-2, 1, -3, 4, -1, 2, 1, -5, 4], 6),
        ([1], 1),
        ([5, 4, -1, 7, 8], 23),
        ([-3, -2, -5, -1], -1),
    ]
    for idx, (nums, exp) in enumerate(cases, 1):
        if sol.maxSubArray(list(nums)) != exp:
            print(f"未通过用例 {idx}")
            ok = False
    if ok:
        print("通过全部测试用例!")
