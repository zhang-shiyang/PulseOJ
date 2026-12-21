#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    {
        vector<int> a = {-2, 1, -3, 4, -1, 2, 1, -5, 4};
        if (Solution().maxSubArray(a) != 6) { cout << "未通过用例 1" << endl; ok = false; }
    }
    {
        vector<int> a = {1};
        if (Solution().maxSubArray(a) != 1) { cout << "未通过用例 2" << endl; ok = false; }
    }
    {
        vector<int> a = {5, 4, -1, 7, 8};
        if (Solution().maxSubArray(a) != 23) { cout << "未通过用例 3" << endl; ok = false; }
    }
    {
        vector<int> a = {-3, -2, -5, -1};
        if (Solution().maxSubArray(a) != -1) { cout << "未通过用例 4: 全负数数组" << endl; ok = false; }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
