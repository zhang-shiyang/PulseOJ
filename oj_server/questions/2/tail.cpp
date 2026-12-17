#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

void Test1() {
    vector<int> nums = {2, 7, 11, 15};
    auto res = Solution().twoSum(nums, 9);
    if (res.size() == 2 && res[0] == 0 && res[1] == 1) {
        cout << "通过用例1: [2,7,11,15], target=9" << endl;
    } else {
        cout << "未通过用例1" << endl;
    }
}

void Test2() {
    vector<int> nums = {3, 2, 4};
    auto res = Solution().twoSum(nums, 6);
    if (res.size() == 2 && res[0] == 1 && res[1] == 2) {
        cout << "通过用例2: [3,2,4], target=6" << endl;
    } else {
        cout << "未通过用例2" << endl;
    }
}

int main() {
    Test1();
    Test2();
    return 0;
}
