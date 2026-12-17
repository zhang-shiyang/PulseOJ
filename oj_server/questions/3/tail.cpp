#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = (Solution().climbStairs(2) == 2) &&
              (Solution().climbStairs(3) == 3) &&
              (Solution().climbStairs(5) == 8);
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    } else {
        cout << "测试用例未通过!" << endl;
    }
    return 0;
}
