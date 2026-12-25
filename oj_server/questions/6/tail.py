
if __name__ == "__main__":
    sol = Solution()
    ok = True
    cases = [("abcabcbb", 3), ("bbbbb", 1), ("pwwkew", 3), ("", 0), ("dvdf", 3)]
    for idx, (s, exp) in enumerate(cases, 1):
        if sol.lengthOfLongestSubstring(s) != exp:
            print(f"未通过用例 {idx}: {s!r}")
            ok = False
    if ok:
        print("通过全部测试用例!")
