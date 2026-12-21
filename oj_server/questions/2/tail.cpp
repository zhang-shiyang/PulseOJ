#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    {
        vector<int> nums = {2, 7, 11, 15};
        auto res = Solution().twoSum(nums, 9);
        if (!(res.size() == 2 && ((res[0] == 0 && res[1] == 1) || (res[0] == 1 && res[1] == 0)))) {
            cout << "未通过用例 1: nums=[2,7,11,15], target=9" << endl;
            ok = false;
        }
    }
    {
        vector<int> nums = {3, 2, 4};
        auto res = Solution().twoSum(nums, 6);
        if (!(res.size() == 2 && ((res[0] == 1 && res[1] == 2) || (res[0] == 2 && res[1] == 1)))) {
            cout << "未通过用例 2: nums=[3,2,4], target=6" << endl;
            ok = false;
        }
    }
    {
        vector<int> nums = {3, 3};
        auto res = Solution().twoSum(nums, 6);
        if (!(res.size() == 2 && ((res[0] == 0 && res[1] == 1) || (res[0] == 1 && res[1] == 0)))) {
            cout << "未通过用例 3: nums=[3,3], target=6" << endl;
            ok = false;
        }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
