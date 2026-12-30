#include <iostream>
#include <vector>
#include <stdexcept>

using namespace std;

class Matrix; // 前置宣告

class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);

private:
    int row, col;
    int value;
    MatrixNode* right; // rowLink：列優先環狀串列的下一個節點
    MatrixNode* down;  // colLink：行優先環狀串列的下一個節點

    MatrixNode(int r = -1, int c = -1, int v = 0)
        : row(r), col(c), value(v), right(this), down(this) {}
};

class Matrix {
    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);

private:
    MatrixNode* dimNode; // 儲存矩陣維度 (rows, cols) 的節點
    MatrixNode* head;    // 兩條環狀鏈結串列共用的表頭節點 (sentinel)

    // 輔助函式：初始化空的維度節點與共用表頭節點
    void initEmpty(int rows = 0, int cols = 0) {
        dimNode = new MatrixNode(rows, cols, 0);
        head = new MatrixNode(-1, -1, 0);
        dimNode->right = head;
        dimNode->down = head;
        head->right = head;
        head->down = head;
    }

    // 輔助函式：釋放所有非零項節點並重設為空矩陣
    void clearNodes() {
        if (!head) return;
        MatrixNode* curr = head->right;
        while (curr != head) {
            MatrixNode* temp = curr;
            curr = curr->right;
            delete temp;
        }
        head->right = head;
        head->down = head;
    }

    // 輔助函式：在 O(t + cols) 時間內建立行優先 (down) 環狀連結
    void buildColumnLinks() {
        int cols = dimNode->col;
        if (cols <= 0) {
            head->down = head;
            return;
        }

        vector<MatrixNode*> colHead(cols, nullptr);
        vector<MatrixNode*> colTail(cols, nullptr);

        for (MatrixNode* curr = head->right; curr != head; curr = curr->right) {
            int c = curr->col;
            if (!colHead[c]) {
                colHead[c] = colTail[c] = curr;
            } else {
                colTail[c]->down = curr;
                colTail[c] = curr;
            }
        }

        MatrixNode* prev = head;
        for (int c = 0; c < cols; ++c) {
            if (colHead[c]) {
                prev->down = colHead[c];
                prev = colTail[c];
            }
        }
        prev->down = head;
    }

public:
    // 預設建構子
    Matrix(int rows = 0, int cols = 0) {
        initEmpty(rows, cols);
    }

    // (c) 複製建構子 (Copy Constructor)
    Matrix(const Matrix& a) {
        initEmpty(a.dimNode->row, a.dimNode->col);
        MatrixNode* rowTail = head;
        for (MatrixNode* curr = a.head->right; curr != a.head; curr = curr->right) {
            MatrixNode* node = new MatrixNode(curr->row, curr->col, curr->value);
            rowTail->right = node;
            rowTail = node;
        }
        rowTail->right = head;
        buildColumnLinks();
    }

    // (d) 指派運算子 (Assignment Operator)
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clearNodes();
            dimNode->row = a.dimNode->row;
            dimNode->col = a.dimNode->col;

            MatrixNode* rowTail = head;
            for (MatrixNode* curr = a.head->right; curr != a.head; curr = curr->right) {
                MatrixNode* node = new MatrixNode(curr->row, curr->col, curr->value);
                rowTail->right = node;
                rowTail = node;
            }
            rowTail->right = head;
            buildColumnLinks();
        }
        return *this;
    }

    // (e) 解構子 (Destructor)
    ~Matrix() {
        clearNodes();
        delete head;
        delete dimNode;
    }

    // (f) 矩陣加法：*this + b
    Matrix operator+(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col) {
            throw invalid_argument("矩陣維度不同，無法相加。");
        }

        Matrix result(dimNode->row, dimNode->col);
        MatrixNode* tail = result.head;
        MatrixNode* pA = head->right;
        MatrixNode* pB = b.head->right;

        while (pA != head && pB != b.head) {
            if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
                tail->right = new MatrixNode(pA->row, pA->col, pA->value);
                tail = tail->right;
                pA = pA->right;
            } else if (pB->row < pA->row || (pB->row == pA->row && pB->col < pA->col)) {
                tail->right = new MatrixNode(pB->row, pB->col, pB->value);
                tail = tail->right;
                pB = pB->right;
            } else {
                int sum = pA->value + pB->value;
                if (sum != 0) {
                    tail->right = new MatrixNode(pA->row, pA->col, sum);
                    tail = tail->right;
                }
                pA = pA->right;
                pB = pB->right;
            }
        }

        while (pA != head) {
            tail->right = new MatrixNode(pA->row, pA->col, pA->value);
            tail = tail->right;
            pA = pA->right;
        }
        while (pB != b.head) {
            tail->right = new MatrixNode(pB->row, pB->col, pB->value);
            tail = tail->right;
            pB = pB->right;
        }

        tail->right = result.head;
        result.buildColumnLinks();
        return result;
    }

    // (g) 矩陣減法：*this - b
    Matrix operator-(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col) {
            throw invalid_argument("矩陣維度不同，無法相減。");
        }

        Matrix result(dimNode->row, dimNode->col);
        MatrixNode* tail = result.head;
        MatrixNode* pA = head->right;
        MatrixNode* pB = b.head->right;

        while (pA != head && pB != b.head) {
            if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
                tail->right = new MatrixNode(pA->row, pA->col, pA->value);
                tail = tail->right;
                pA = pA->right;
            } else if (pB->row < pA->row || (pB->row == pA->row && pB->col < pA->col)) {
                tail->right = new MatrixNode(pB->row, pB->col, -pB->value);
                tail = tail->right;
                pB = pB->right;
            } else {
                int diff = pA->value - pB->value;
                if (diff != 0) {
                    tail->right = new MatrixNode(pA->row, pA->col, diff);
                    tail = tail->right;
                }
                pA = pA->right;
                pB = pB->right;
            }
        }

        while (pA != head) {
            tail->right = new MatrixNode(pA->row, pA->col, pA->value);
            tail = tail->right;
            pA = pA->right;
        }
        while (pB != b.head) {
            tail->right = new MatrixNode(pB->row, pB->col, -pB->value);
            tail = tail->right;
            pB = pB->right;
        }

        tail->right = result.head;
        result.buildColumnLinks();
        return result;
    }

    // (h) 矩陣乘法：*this * b
    Matrix operator*(const Matrix& b) const {
        if (dimNode->col != b.dimNode->row) {
            throw invalid_argument("矩陣維度不相容，無法相乘。");
        }

        Matrix result(dimNode->row, b.dimNode->col);
        MatrixNode* resTail = result.head;

        MatrixNode* rowStart = head->right;
        while (rowStart != head) {
            int currRow = rowStart->row;

            MatrixNode* rowEnd = rowStart;
            while (rowEnd != head && rowEnd->row == currRow) {
                rowEnd = rowEnd->right;
            }

            MatrixNode* colStart = b.head->down;
            while (colStart != b.head) {
                int currCol = colStart->col;
                int dotProduct = 0;

                MatrixNode* pA = rowStart;
                MatrixNode* pB = colStart;

                while (pA != rowEnd && pB != b.head && pB->col == currCol) {
                    if (pA->col < pB->row) {
                        pA = pA->right;
                    } else if (pB->row < pA->col) {
                        pB = pB->down;
                    } else {
                        dotProduct += pA->value * pB->value;
                        pA = pA->right;
                        pB = pB->down;
                    }
                }

                while (pB != b.head && pB->col == currCol) {
                    pB = pB->down;
                }

                if (dotProduct != 0) {
                    resTail->right = new MatrixNode(currRow, currCol, dotProduct);
                    resTail = resTail->right;
                }
                colStart = pB;
            }
            rowStart = rowEnd;
        }

        resTail->right = result.head;
        result.buildColumnLinks();
        return result;
    }

    // (i) 轉置矩陣 (Transpose)
    Matrix Transpose() const {
        Matrix result(dimNode->col, dimNode->row);
        MatrixNode* resTail = result.head;

        for (MatrixNode* curr = head->down; curr != head; curr = curr->down) {
            resTail->right = new MatrixNode(curr->col, curr->row, curr->value);
            resTail = resTail->right;
        }

        resTail->right = result.head;
        result.buildColumnLinks();
        return result;
    }
};

// (a) 輸入運算子 >>
istream& operator>>(istream& is, Matrix& m) {
    m.clearNodes();
    int rows, cols, numTerms;
    if (!(is >> rows >> cols >> numTerms)) return is;

    m.dimNode->row = rows;
    m.dimNode->col = cols;

    MatrixNode* rowTail = m.head;
    for (int i = 0; i < numTerms; ++i) {
        int r, c, v;
        is >> r >> c >> v;
        if (v != 0) {
            MatrixNode* node = new MatrixNode(r, c, v);
            rowTail->right = node;
            rowTail = node;
        }
    }
    rowTail->right = m.head;
    m.buildColumnLinks();
    return is;
}

// (b) 輸出運算子 <<
ostream& operator<<(ostream& os, const Matrix& m) {
    int count = 0;
    for (MatrixNode* curr = m.head->right; curr != m.head; curr = curr->right) {
        ++count;
    }
    os << m.dimNode->row << " " << m.dimNode->col << " " << count << "\n";
    for (MatrixNode* curr = m.head->right; curr != m.head; curr = curr->right) {
        os << "(" << curr->row << ", " << curr->col << ", " << curr->value << ")\n";
    }
    return os;
}

// 測試用主程式
int main() {
    Matrix A, B;

    if (!(cin >> A >> B)) {
        return 0;
    }

    cout << "矩陣 A:\n" << A << "\n";
    cout << "矩陣 B:\n" << B << "\n";

    Matrix C(A);
    Matrix D;
    D = B;

    try {
        cout << "A + B:\n" << (A + B) << "\n";
        cout << "A - B:\n" << (A - B) << "\n";
    } catch (const exception& e) {
        cout << "跳過加減法：" << e.what() << "\n\n";
    }

    try {
        cout << "A * B:\n" << (A * B) << "\n";
    } catch (const exception& e) {
        cout << "跳過乘法：" << e.what() << "\n\n";
    }

    cout << "A 的轉置矩陣:\n" << A.Transpose() << "\n";

    return 0;
}

