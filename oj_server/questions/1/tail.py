
if __name__ == "__main__":
    sol = Solution()
    ok = True
    if not sol.isPalindrome(121):
        print("未通过用例 1: x = 121 (期望 True)")
        ok = False
    if sol.isPalindrome(-121):
        print("未通过用例 2: x = -121 (期望 False)")
        ok = False
    if sol.isPalindrome(10):
        print("未通过用例 3: x = 10 (期望 False)")
        ok = False
    if not sol.isPalindrome(0):
        print("未通过用例 4: x = 0 (期望 True)")
        ok = False
    if ok:
        print("通过全部测试用例!")
