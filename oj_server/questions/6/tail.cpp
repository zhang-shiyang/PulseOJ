#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    if (Solution().lengthOfLongestSubstring("abcabcbb") != 3) { cout << "未通过用例 1: abcabcbb" << endl; ok = false; }
    if (Solution().lengthOfLongestSubstring("bbbbb") != 1) { cout << "未通过用例 2: bbbbb" << endl; ok = false; }
    if (Solution().lengthOfLongestSubstring("pwwkew") != 3) { cout << "未通过用例 3: pwwkew" << endl; ok = false; }
    if (Solution().lengthOfLongestSubstring("") != 0) { cout << "未通过用例 4: 空字符串" << endl; ok = false; }
    if (Solution().lengthOfLongestSubstring("dvdf") != 3) { cout << "未通过用例 5: dvdf" << endl; ok = false; }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
