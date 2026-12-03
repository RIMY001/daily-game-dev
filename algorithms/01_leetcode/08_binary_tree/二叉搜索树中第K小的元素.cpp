#include <iostream>
#include <stack>
#include <vector>
using namespace std;

// 定义二叉树节点结构（题目给定）
struct TreeNode {
    int val;
    TreeNode* left;
    TreeNode* right;
    TreeNode() : val(0), left(nullptr), right(nullptr) {}
    TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
    TreeNode(int x, TreeNode* left, TreeNode* right) : val(x), left(left), right(right) {}
};

class Solution {
public:
    int kthSmallest(TreeNode* root, int k) {
        stack<TreeNode*> nodeStack; // 栈用于存储节点指针，模拟递归调用栈
        TreeNode* current = root;   // 当前遍历节点，初始指向根节点
        int count = 0;              // 记录已按中序顺序访问的节点数

        // 循环直到找到第k个节点或遍历完整个树
        while (current != nullptr || !nodeStack.empty()) {
            // 1. 一直向左走，将路径上的节点入栈
            // 这保证了栈底是最左下的节点（当前子树最小），符合中序遍历“先左”的顺序
            while (current != nullptr) {
                nodeStack.push(current);
                current = current->left; // 移动到左子节点
            }

            // 2. 栈顶元素即为当前子树中最小的未访问节点（中序遍历的“根”）
            current = nodeStack.top(); // 获取栈顶节点（最左节点）
            nodeStack.pop();           // 弹出栈顶，表示即将访问该节点

            // 3. 访问当前节点（中序遍历的“根”部分）
            count++; // 访问计数加1，表示已访问一个节点（按升序）
            if (count == k) {
                // 如果访问的节点数达到k，说明当前节点就是第k小的元素，直接返回其值
                return current->val;
            }

            // 4. 转向右子树，继续中序遍历（处理当前节点的右子树）
            current = current->right; // 移动到右子节点，下一轮循环会处理右子树的左路径
        }

        // 理论上不会执行到这里，因为题目保证1 <= k <= n（节点总数）
        // 若k超出范围或树为空且k>0，则返回-1表示未找到
        return -1;
    }
};

// --- 以下为测试主函数，用于在VS中运行并验证示例 ---
int main() {
    Solution sol;

    // 示例1: root = [3,1,4,null,2], k = 1/2/3/4
    // 树结构：
    //       3
    //      / \
    //     1   4
    //      \
    //       2
    TreeNode* n3_1 = new TreeNode(3);
    TreeNode* n1_1 = new TreeNode(1);
    TreeNode* n4_1 = new TreeNode(4);
    TreeNode* n2_1 = new TreeNode(2);
    n3_1->left = n1_1; n3_1->right = n4_1;
    n1_1->right = n2_1; // n1_1->left is null
    cout << "示例1 (k=1): " << sol.kthSmallest(n3_1, 1) << endl; // 期望输出: 1
    cout << "示例1 (k=2): " << sol.kthSmallest(n3_1, 2) << endl; // 期望输出: 2
    cout << "示例1 (k=3): " << sol.kthSmallest(n3_1, 3) << endl; // 期望输出: 3
    cout << "示例1 (k=4): " << sol.kthSmallest(n3_1, 4) << endl; // 期望输出: 4

    // 示例2: root = [5,3,6,2,4,null,null,1], k = 1/3/6
    // 树结构：
    //       5
    //      / \
    //     3   6
    //    / \
    //   2   4
    //  /
    // 1
    TreeNode* n5_2 = new TreeNode(5);
    TreeNode* n3_2 = new TreeNode(3);
    TreeNode* n6_2 = new TreeNode(6);
    TreeNode* n2_2 = new TreeNode(2);
    TreeNode* n4_2 = new TreeNode(4);
    TreeNode* n1_2 = new TreeNode(1);
    n5_2->left = n3_2; n5_2->right = n6_2;
    n3_2->left = n2_2; n3_2->right = n4_2;
    n2_2->left = n1_2;
    cout << "示例2 (k=3): " << sol.kthSmallest(n5_2, 3) << endl; // 期望输出: 3
    cout << "示例2 (k=1): " << sol.kthSmallest(n5_2, 1) << endl; // 期望输出: 1
    cout << "示例2 (k=6): " << sol.kthSmallest(n5_2, 6) << endl; // 期望输出: 6

    // 释放内存（简单方式，实际项目中可用智能指针或后序遍历释放）
    // 此处省略，因程序即将结束，OS会回收
    return 0;
}