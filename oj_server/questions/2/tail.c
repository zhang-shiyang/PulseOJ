
int main(void) {
    bool ok = true;
    {
        int nums[] = {2, 7, 11, 15};
        int sz = 0;
        int* res = twoSum(nums, 4, 9, &sz);
        if (!(res && sz == 2 && ((res[0] == 0 && res[1] == 1) || (res[0] == 1 && res[1] == 0)))) {
            printf("未通过用例 1: nums=[2,7,11,15], target=9\n");
            ok = false;
        }
        free(res);
    }
    {
        int nums[] = {3, 2, 4};
        int sz = 0;
        int* res = twoSum(nums, 3, 6, &sz);
        if (!(res && sz == 2 && ((res[0] == 1 && res[1] == 2) || (res[0] == 2 && res[1] == 1)))) {
            printf("未通过用例 2: nums=[3,2,4], target=6\n");
            ok = false;
        }
        free(res);
    }
    {
        int nums[] = {3, 3};
        int sz = 0;
        int* res = twoSum(nums, 2, 6, &sz);
        if (!(res && sz == 2 && ((res[0] == 0 && res[1] == 1) || (res[0] == 1 && res[1] == 0)))) {
            printf("未通过用例 3: nums=[3,3], target=6\n");
            ok = false;
        }
        free(res);
    }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
