#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    if (!Solution().isPalindrome(121)) {
        cout << "未通过用例 1: x = 121 (期望 true)" << endl;
        ok = false;
    }
    if (Solution().isPalindrome(-121)) {
        cout << "未通过用例 2: x = -121 (期望 false)" << endl;
        ok = false;
    }
    if (Solution().isPalindrome(10)) {
        cout << "未通过用例 3: x = 10 (期望 false)" << endl;
        ok = false;
    }
    if (!Solution().isPalindrome(0)) {
        cout << "未通过用例 4: x = 0 (期望 true)" << endl;
        ok = false;
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
