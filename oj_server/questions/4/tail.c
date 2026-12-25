
int main(void) {
    bool ok = true;
    if (!isValid("()")) { printf("未通过用例 1: ()\n"); ok = false; }
    if (!isValid("()[]{}")) { printf("未通过用例 2: ()[]{}\n"); ok = false; }
    if (isValid("(]")) { printf("未通过用例 3: (]\n"); ok = false; }
    if (isValid("([)]")) { printf("未通过用例 4: ([)]\n"); ok = false; }
    if (!isValid("{[]}")) { printf("未通过用例 5: {[]}\n"); ok = false; }
    if (isValid("]")) { printf("未通过用例 6: ]\n"); ok = false; }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
