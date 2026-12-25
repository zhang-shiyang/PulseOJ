
int main(void) {
    bool ok = true;
    if (!isPalindrome(121)) { printf("未通过用例 1: x = 121 (期望 true)\n"); ok = false; }
    if (isPalindrome(-121)) { printf("未通过用例 2: x = -121 (期望 false)\n"); ok = false; }
    if (isPalindrome(10)) { printf("未通过用例 3: x = 10 (期望 false)\n"); ok = false; }
    if (!isPalindrome(0)) { printf("未通过用例 4: x = 0 (期望 true)\n"); ok = false; }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
