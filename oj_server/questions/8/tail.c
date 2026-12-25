
static int _cmp_int(const void* a, const void* b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

static int _cmp_tri(const void* a, const void* b) {
    const int* x = *(const int* const*)a;
    const int* y = *(const int* const*)b;
    for (int i = 0; i < 3; ++i) {
        if (x[i] != y[i]) return (x[i] > y[i]) - (x[i] < y[i]);
    }
    return 0;
}

int main(void) {
    bool ok = true;
    {
        int nums[] = {-1, 0, 1, 2, -1, -4};
        int sz = 0; int* cols = NULL;
        int** res = threeSum(nums, 6, &sz, &cols);
        if (sz != 2 || !res) {
            printf("未通过用例 1: [-1,0,1,2,-1,-4]\n"); ok = false;
        } else {
            for (int i = 0; i < sz; ++i) qsort(res[i], 3, sizeof(int), _cmp_int);
            qsort(res, sz, sizeof(int*), _cmp_tri);
            int e0[] = {-1, -1, 2}, e1[] = {-1, 0, 1};
            for (int j = 0; j < 3; ++j) {
                if (res[0][j] != e0[j] || res[1][j] != e1[j]) ok = false;
            }
            if (!ok) printf("未通过用例 1: [-1,0,1,2,-1,-4]\n");
        }
        if (res) { for (int i = 0; i < sz; ++i) free(res[i]); free(res); }
        free(cols);
    }
    {
        int nums[] = {0, 1, 1};
        int sz = 0; int* cols = NULL;
        int** res = threeSum(nums, 3, &sz, &cols);
        if (sz != 0) { printf("未通过用例 2: [0,1,1]\n"); ok = false; }
        if (res) { for (int i = 0; i < sz; ++i) free(res[i]); free(res); }
        free(cols);
    }
    {
        int nums[] = {0, 0, 0, 0};
        int sz = 0; int* cols = NULL;
        int** res = threeSum(nums, 4, &sz, &cols);
        if (!(sz == 1 && res && res[0][0] == 0 && res[0][1] == 0 && res[0][2] == 0)) {
            printf("未通过用例 3: [0,0,0,0]\n"); ok = false;
        }
        if (res) { for (int i = 0; i < sz; ++i) free(res[i]); free(res); }
        free(cols);
    }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
