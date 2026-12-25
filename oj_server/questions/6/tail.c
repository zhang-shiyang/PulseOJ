
int main(void) {
    bool ok = true;
    if (lengthOfLongestSubstring("abcabcbb") != 3) { printf("未通过用例 1: abcabcbb\n"); ok = false; }
    if (lengthOfLongestSubstring("bbbbb") != 1) { printf("未通过用例 2: bbbbb\n"); ok = false; }
    if (lengthOfLongestSubstring("pwwkew") != 3) { printf("未通过用例 3: pwwkew\n"); ok = false; }
    if (lengthOfLongestSubstring("") != 0) { printf("未通过用例 4: 空字符串\n"); ok = false; }
    if (lengthOfLongestSubstring("dvdf") != 3) { printf("未通过用例 5: dvdf\n"); ok = false; }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
