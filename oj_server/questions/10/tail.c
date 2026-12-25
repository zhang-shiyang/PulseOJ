
int main(void) {
    bool ok = true;
    { int h[] = {0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1}; if (trap(h, 12) != 6) { printf("未通过用例 1: 期望 6\n"); ok = false; } }
    { int h[] = {4, 2, 0, 3, 2, 5}; if (trap(h, 6) != 9) { printf("未通过用例 2: 期望 9\n"); ok = false; } }
    { int h[] = {1, 2, 3, 4}; if (trap(h, 4) != 0) { printf("未通过用例 3: 期望 0\n"); ok = false; } }
    { if (trap(NULL, 0) != 0) { printf("未通过用例 4: 空数组期望 0\n"); ok = false; } }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
