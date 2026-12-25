
int main(void) {
    bool ok = (climbStairs(2) == 2) && (climbStairs(3) == 3) && (climbStairs(5) == 8);
    if (ok) printf("通过全部测试用例!\n");
    else printf("测试用例未通过!\n");
    return 0;
}
