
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
    while (head && guard++ < 2000) {
        struct ListNode* nxt = head->next;
        free(head);
        head = nxt;
    }
}

int main(void) {
    bool ok = true;
    {
        int a1[] = {1, 4, 5}, a2[] = {1, 3, 4}, a3[] = {2, 6};
        int exp[] = {1, 1, 2, 3, 4, 4, 5, 6};
        struct ListNode* lists[3] = {_build_list(a1, 3), _build_list(a2, 3), _build_list(a3, 3)};
        struct ListNode* merged = mergeKLists(lists, 3);
        if (!_eq_list(merged, exp, 8)) { printf("未通过用例 1: [[1,4,5],[1,3,4],[2,6]]\n"); ok = false; }
        _free_list(merged);
    }
    if (mergeKLists(NULL, 0) != NULL) { printf("未通过用例 2: []\n"); ok = false; }
    {
        int a[] = {-2, 0, 5}, exp[] = {-2, 0, 5};
        struct ListNode* lists[3] = {NULL, _build_list(a, 3), NULL};
        struct ListNode* merged = mergeKLists(lists, 3);
        if (!_eq_list(merged, exp, 3)) { printf("未通过用例 3: 含空链表与负数\n"); ok = false; }
        _free_list(merged);
    }
    if (ok) printf("通过全部测试用例!\n");
    return 0;
}
