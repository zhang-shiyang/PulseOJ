#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

static ListNode* buildList(const vector<int>& vals) {
    ListNode dummy(0);
    ListNode* cur = &dummy;
    for (int v : vals) {
        cur->next = new ListNode(v);
        cur = cur->next;
    }
    return dummy.next;
}

static vector<int> toVec(ListNode* head) {
    vector<int> out;
    int guard = 0;
    while (head && guard++ < 2000) {
        out.push_back(head->val);
        head = head->next;
    }
    return out;
}

static void freeList(ListNode* head) {
    int guard = 0;
    while (head && guard++ < 2000) {
        ListNode* nxt = head->next;
        delete head;
        head = nxt;
    }
}

int main() {
    bool ok = true;
    {
        vector<ListNode*> lists = {
            buildList({1, 4, 5}),
            buildList({1, 3, 4}),
            buildList({2, 6})
        };
        ListNode* merged = Solution().mergeKLists(lists);
        vector<int> exp = {1, 1, 2, 3, 4, 4, 5, 6};
        if (toVec(merged) != exp) {
            cout << "未通过用例 1: [[1,4,5],[1,3,4],[2,6]]" << endl;
            ok = false;
        }
        freeList(merged);
    }
    {
        vector<ListNode*> lists;
        if (Solution().mergeKLists(lists) != nullptr) {
            cout << "未通过用例 2: []" << endl;
            ok = false;
        }
    }
    {
        vector<ListNode*> lists = {nullptr, buildList({-2, 0, 5}), nullptr};
        ListNode* merged = Solution().mergeKLists(lists);
        vector<int> exp = {-2, 0, 5};
        if (toVec(merged) != exp) {
            cout << "未通过用例 3: 含空链表与负数" << endl;
            ok = false;
        }
        freeList(merged);
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
