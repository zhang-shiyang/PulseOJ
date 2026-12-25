
def _build_list(vals):
    dummy = ListNode(0)
    cur = dummy
    for v in vals:
        cur.next = ListNode(v)
        cur = cur.next
    return dummy.next


def _to_list(head):
    out = []
    guard = 0
    while head and guard < 2000:
        out.append(head.val)
        head = head.next
        guard += 1
    return out


if __name__ == "__main__":
    sol = Solution()
    ok = True
    r1 = sol.mergeKLists([_build_list([1, 4, 5]), _build_list([1, 3, 4]), _build_list([2, 6])])
    if _to_list(r1) != [1, 1, 2, 3, 4, 4, 5, 6]:
        print("未通过用例 1: [[1,4,5],[1,3,4],[2,6]]")
        ok = False
    if sol.mergeKLists([]) is not None:
        print("未通过用例 2: []")
        ok = False
    r3 = sol.mergeKLists([None, _build_list([-2, 0, 5]), None])
    if _to_list(r3) != [-2, 0, 5]:
        print("未通过用例 3: 含空链表与负数")
        ok = False
    if ok:
        print("通过全部测试用例!")
