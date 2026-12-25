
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
    while head and guard < 1000:
        out.append(head.val)
        head = head.next
        guard += 1
    return out


if __name__ == "__main__":
    sol = Solution()
    ok = True
    if _to_list(sol.reverseList(_build_list([1, 2, 3, 4, 5]))) != [5, 4, 3, 2, 1]:
        print("未通过用例 1: [1,2,3,4,5]")
        ok = False
    if _to_list(sol.reverseList(_build_list([1, 2]))) != [2, 1]:
        print("未通过用例 2: [1,2]")
        ok = False
    if sol.reverseList(None) is not None:
        print("未通过用例 3: []")
        ok = False
    if ok:
        print("通过全部测试用例!")
