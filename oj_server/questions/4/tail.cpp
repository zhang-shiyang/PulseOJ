#ifndef COMPILER_ONLINE
#include "header.cpp"
#endif

int main() {
    bool ok = true;
    if (!Solution().isValid("()")) { cout << "未通过用例 1: ()" << endl; ok = false; }
    if (!Solution().isValid("()[]{}")) { cout << "未通过用例 2: ()[]{}" << endl; ok = false; }
    if (Solution().isValid("(]")) { cout << "未通过用例 3: (]" << endl; ok = false; }
    if (Solution().isValid("([)]")) { cout << "未通过用例 4: ([)]" << endl; ok = false; }
    if (!Solution().isValid("{[]}")) { cout << "未通过用例 5: {[]}" << endl; ok = false; }
    if (Solution().isValid("]")) { cout << "未通过用例 6: ]" << endl; ok = false; }
    if (ok) {
        cout << "通过全部测试用例!" << endl;
    }
    return 0;
}
