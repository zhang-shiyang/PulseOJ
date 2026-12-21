#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    {
        vector<int> h = {0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1};
        if (Solution().trap(h) != 6) { cout << "未通过用例 1: 期望 6" << endl; ok = false; }
    }
    {
        vector<int> h = {4, 2, 0, 3, 2, 5};
        if (Solution().trap(h) != 9) { cout << "未通过用例 2: 期望 9" << endl; ok = false; }
    }
    {
        vector<int> h = {1, 2, 3, 4};
        if (Solution().trap(h) != 0) { cout << "未通过用例 3: 单调递增期望 0" << endl; ok = false; }
    }
    {
        vector<int> h = {};
        if (Solution().trap(h) != 0) { cout << "未通过用例 4: 空数组期望 0" << endl; ok = false; }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
