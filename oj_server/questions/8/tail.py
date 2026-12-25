
def _norm(v):
    return sorted(sorted(t) for t in v)


if __name__ == "__main__":
    sol = Solution()
    ok = True
    if _norm(sol.threeSum([-1, 0, 1, 2, -1, -4])) != [[-1, -1, 2], [-1, 0, 1]]:
        print("未通过用例 1: [-1,0,1,2,-1,-4]")
        ok = False
    if sol.threeSum([0, 1, 1]) != []:
        print("未通过用例 2: [0,1,1]")
        ok = False
    if _norm(sol.threeSum([0, 0, 0, 0])) != [[0, 0, 0]]:
        print("未通过用例 3: [0,0,0,0]")
        ok = False
    if ok:
        print("通过全部测试用例!")
