
int main(void) {
    bool ok = true;
    if (minDistance("horse", "ros") != 3) { printf("未通过用例 1: horse -> ros\n"); ok = false; }
    if (minDistance("intention", "execution") != 5) { printf("未通过用例 2: intention -> execution\n"); ok = false; }
    if (minDistance("", "abc") != 3) { printf("未通过用例 3: 空串转 abc\n"); ok = false; }
    if (minDistance("same", "same") != 0) { printf("未通过用例 4: 相同字符串\n"); ok = false; }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
