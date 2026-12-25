
static struct ListNode* _build_list(const int* a, int n) {
    struct ListNode dummy = {0, NULL};
    struct ListNode* cur = &dummy;
    for (int i = 0; i < n; ++i) {
        struct ListNode* node = (struct ListNode*)malloc(sizeof(struct ListNode));
        node->val = a[i];
        node->next = NULL;
        cur->next = node;
        cur = node;
    }
    return dummy.next;
}

static bool _eq_list(struct ListNode* head, const int* exp, int n) {
    for (int i = 0; i < n; ++i) {
        if (!head || head->val != exp[i]) return false;
        head = head->next;
    }
    return head == NULL;
}

static void _free_list(struct ListNode* head) {
    int guard = 0;
    while (head && guard++ < 1000) {
        struct ListNode* nxt = head->next;
        free(head);
        head = nxt;
    }
}

int main(void) {
    bool ok = true;
    {
        int a[] = {1, 2, 3, 4, 5}, e[] = {5, 4, 3, 2, 1};
        struct ListNode* r = reverseList(_build_list(a, 5));
        if (!_eq_list(r, e, 5)) { printf("未通过用例 1: [1,2,3,4,5]\n"); ok = false; }
        _free_list(r);
    }
    {
        int a[] = {1, 2}, e[] = {2, 1};
        struct ListNode* r = reverseList(_build_list(a, 2));
        if (!_eq_list(r, e, 2)) { printf("未通过用例 2: [1,2]\n"); ok = false; }
        _free_list(r);
    }
    if (reverseList(NULL) != NULL) { printf("未通过用例 3: []\n"); ok = false; }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
