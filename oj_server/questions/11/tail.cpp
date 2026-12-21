#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    if (Solution().minDistance("horse", "ros") != 3) { cout << "未通过用例 1: horse -> ros" << endl; ok = false; }
    if (Solution().minDistance("intention", "execution") != 5) { cout << "未通过用例 2: intention -> execution" << endl; ok = false; }
    if (Solution().minDistance("", "abc") != 3) { cout << "未通过用例 3: 空串转 abc" << endl; ok = false; }
    if (Solution().minDistance("same", "same") != 0) { cout << "未通过用例 4: 相同字符串" << endl; ok = false; }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
