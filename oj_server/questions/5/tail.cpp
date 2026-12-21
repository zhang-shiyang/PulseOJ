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
    while (head && guard++ < 1000) {
        out.push_back(head->val);
        head = head->next;
    }
    return out;
}

static void freeList(ListNode* head) {
    int guard = 0;
    while (head && guard++ < 1000) {
        ListNode* nxt = head->next;
        delete head;
        head = nxt;
    }
}

int main() {
    bool ok = true;
    {
        ListNode* h = buildList({1, 2, 3, 4, 5});
        ListNode* r = Solution().reverseList(h);
        if (toVec(r) != vector<int>({5, 4, 3, 2, 1})) {
            cout << "未通过用例 1: [1,2,3,4,5]" << endl;
            ok = false;
        }
        freeList(r);
    }
    {
        ListNode* h = buildList({1, 2});
        ListNode* r = Solution().reverseList(h);
        if (toVec(r) != vector<int>({2, 1})) {
            cout << "未通过用例 2: [1,2]" << endl;
            ok = false;
        }
        freeList(r);
    }
    {
        ListNode* r = Solution().reverseList(nullptr);
        if (r != nullptr) {
            cout << "未通过用例 3: []" << endl;
            ok = false;
        }
    }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
