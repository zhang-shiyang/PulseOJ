#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

static vector<vector<int>> normalize(vector<vector<int>> v) {
    for (auto& tri : v) sort(tri.begin(), tri.end());
    sort(v.begin(), v.end());
    return v;
}

int main() {
    bool ok = true;
    {
        vector<int> nums = {-1, 0, 1, 2, -1, -4};
        auto got = normalize(Solution().threeSum(nums));
        vector<vector<int>> exp = {{-1, -1, 2}, {-1, 0, 1}};
        if (got != exp) { cout << "未通过用例 1: [-1,0,1,2,-1,-4]" << endl; ok = false; }
    }
    {
        vector<int> nums = {0, 1, 1};
        if (!Solution().threeSum(nums).empty()) { cout << "未通过用例 2: [0,1,1]" << endl; ok = false; }
    }
    {
        vector<int> nums = {0, 0, 0, 0};
        vector<vector<int>> exp = {{0, 0, 0}};
        if (normalize(Solution().threeSum(nums)) != exp) { cout << "未通过用例 3: [0,0,0,0]" << endl; ok = false; }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
