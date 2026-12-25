
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [
        ([2, 7, 11, 15], 9, {0, 1}),
        ([3, 2, 4], 6, {1, 2}),
        ([3, 3], 6, {0, 1}),
    ]
    for idx, (nums, target, exp) in enumerate(cases, 1):
        res = sol.twoSum(list(nums), target)
        if not (isinstance(res, list) and len(res) == 2 and set(res) == exp):
            print(f"未通过用例 {idx}: nums={nums}, target={target}")
            ok = False
    if ok:
        print("通过全部测试用例!")
