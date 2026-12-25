
if __name__ == "__main__":
    sol = Solution()
    ok = (sol.climbStairs(2) == 2) and (sol.climbStairs(3) == 3) and (sol.climbStairs(5) == 8)
    if ok:
        print("通过全部测试用例!")
    else:
        print("测试用例未通过!")
