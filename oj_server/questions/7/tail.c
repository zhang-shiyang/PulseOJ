
int main(void) {
    bool ok = true;
    { int a[] = {-2, 1, -3, 4, -1, 2, 1, -5, 4}; if (maxSubArray(a, 9) != 6) { printf("未通过用例 1\n"); ok = false; } }
    { int a[] = {1}; if (maxSubArray(a, 1) != 1) { printf("未通过用例 2\n"); ok = false; } }
    { int a[] = {5, 4, -1, 7, 8}; if (maxSubArray(a, 5) != 23) { printf("未通过用例 3\n"); ok = false; } }
    { int a[] = {-3, -2, -5, -1}; if (maxSubArray(a, 4) != -1) { printf("未通过用例 4: 全负数数组\n"); ok = false; } }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
