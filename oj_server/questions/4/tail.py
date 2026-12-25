
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [("()", True), ("()[]{}", True), ("(]", False), ("([)]", False), ("{[]}", True), ("]", False)]
    for idx, (s, exp) in enumerate(cases, 1):
        if sol.isValid(s) != exp:
            print(f"未通过用例 {idx}: {s}")
            ok = False
    if ok:
        print("通过全部测试用例!")
