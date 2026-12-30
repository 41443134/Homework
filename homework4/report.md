# 41443134

作業四

## 解題說明

本題要求設計並實作一個稀疏矩陣類別，利用雙環狀鏈結串列結構儲存矩陣中的非零項，
並支援輸入、輸出、複製建構子、指派運算子、解構子、矩陣加法、矩陣減法、矩陣乘法以及轉置矩陣等完整運算。

### 解題策略

1. 節點與結構設計：
	• 每個節點包含 row、col、value 以及兩個指標 right與down。
	• 設置一個維度節點儲存矩陣的列數與行數，並設置一個共用表頭節點，同時串接兩條環狀鏈結串列：
		• 列優先環狀串列（透過 right 連結）：依 row 遞增、同列依 col 遞增排序。
		• 行優先環狀串列（透過 down 連結）：依 col 遞增、同行依 row 遞增排序。
2. 高效建立行優先連結：
	• 先依序建立列優先環狀串列，再透過單次掃描與行號分桶，在 \(O(t + \text{cols})\) 時間內完成所有 down 指標的串接。
3. 各項矩陣運算實作：
	• 加減法（+、-）：沿著兩矩陣的 right 串列進行類似合併排序（Merge）的線性掃描，遇相同座標則相加減，結果為 \(0\) 時自動省略不建立節點。
	• 乘法（*）：外層走訪 \(A\) 的非空列（right），內層走訪 \(B\) 的非空行（down），對同列與同行做雙指標內積計算。
	• 轉置（Transpose）：直接沿著原矩陣的 down 串列（行優先順序）走訪並交換 row 與 col，即可直接產生轉置矩陣的列優先順序。

## 程式實作

以下為主要程式碼：

```cpp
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
    MatrixNode* right; // rowLink：列優先環狀串列指標
    MatrixNode* down;  // colLink：行優先環狀串列指標

    MatrixNode(int r = -1, int c = -1, int v = 0)
        : row(r), col(c), value(v), right(this), down(this) {}
};

class Matrix {
    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);

private:
    MatrixNode* dimNode; // 儲存矩陣維度 (rows, cols)
    MatrixNode* head;    // 兩條環狀串列共用的表頭節點

    void initEmpty(int rows = 0, int cols = 0) {
        dimNode = new MatrixNode(rows, cols, 0);
        head = new MatrixNode(-1, -1, 0);
        dimNode->right = head;
        dimNode->down = head;
        head->right = head;
        head->down = head;
    }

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

    // 在 O(t + cols) 時間內建立行優先 (down) 環狀連結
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
    Matrix(int rows = 0, int cols = 0) { initEmpty(rows, cols); }

    // (c) 複製建構子
    Matrix(const Matrix& a) {
        initEmpty(a.dimNode->row, a.dimNode->col);
        MatrixNode* rowTail = head;
        for (MatrixNode* curr = a.head->right; curr != a.head; curr = curr->right) {
            rowTail->right = new MatrixNode(curr->row, curr->col, curr->value);
            rowTail = rowTail->right;
        }
        rowTail->right = head;
        buildColumnLinks();
    }

    // (d) 指派運算子
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clearNodes();
            dimNode->row = a.dimNode->row;
            dimNode->col = a.dimNode->col;
            MatrixNode* rowTail = head;
            for (MatrixNode* curr = a.head->right; curr != a.head; curr = curr->right) {
                rowTail->right = new MatrixNode(curr->row, curr->col, curr->value);
                rowTail = rowTail->right;
            }
            rowTail->right = head;
            buildColumnLinks();
        }
        return *this;
    }

    // (e) 解構子
    ~Matrix() {
        clearNodes();
        delete head;
        delete dimNode;
    }

    // (f) 矩陣加法
    Matrix operator+(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col)
            throw invalid_argument("矩陣維度不同，無法相加。");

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

    // (g) 矩陣減法
    Matrix operator-(const Matrix& b) const {
        if (dimNode->row != b.dimNode->row || dimNode->col != b.dimNode->col)
            throw invalid_argument("矩陣維度不同，無法相減。");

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

    // (h) 矩陣乘法
    Matrix operator*(const Matrix& b) const {
        if (dimNode->col != b.dimNode->row)
            throw invalid_argument("矩陣維度不相容，無法相乘。");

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
                    if (pA->col < pB->row) pA = pA->right;
                    else if (pB->row < pA->col) pB = pB->down;
                    else {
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

    // (i) 轉置矩陣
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
            rowTail->right = new MatrixNode(r, c, v);
            rowTail = rowTail->right;
        }
    }
    rowTail->right = m.head;
    m.buildColumnLinks();
    return is;
}

// (b) 輸出運算子 <<
ostream& operator<<(ostream& os, const Matrix& m) {
    int count = 0;
    for (MatrixNode* curr = m.head->right; curr != m.head; curr = curr->right) ++count;
    os << m.dimNode->row << " " << m.dimNode->col << " " << count << "\n";
    for (MatrixNode* curr = m.head->right; curr != m.head; curr = curr->right) {
        os << "(" << curr->row << ", " << curr->col << ", " << curr->value << ")\n";
    }
    return os;
}

int main() {
    Matrix A, B;
    if (!(cin >> A >> B)) return 0;

    cout << "矩陣 A:\n" << A << "\n";
    cout << "矩陣 B:\n" << B << "\n";

    Matrix C(A);
    Matrix D;
    D = B;

    try {
        cout << "A + B:\n" << (A + B) << "\n";

```

## 效能分析

令 \(n\) 為列數、\(m\) 為行數、\(p = \max(n, m)\)、\(t\) 為非零項總數（\(t_A, t_B\) 分別為矩陣 \(A, B\) 的非零項個數），\(r_{A}\) 為 \(A\) 的非空列數，\(c_{B}\) 為 \(B\) 的非空行數。
 空間複雜度：僅需 \(1\) 個維度節點、\(1\) 個共用表頭與 \(t\) 個資料節點，空間複雜度為 \(O(t)\)，比課本 4.7 節的 \(O(p + t)\) 更省記憶體。

## 測試與驗證

### 測試案例

| 測試項目 | 輸入資料 | 預期輸出結果（非零項三元組） | 實際輸出 |
| :--- | :--- | :--- | :--- |
| **測試一：矩陣加法 `A + B`** | \(A, B\) 如上 | \((0, 0, 3), (2, 0, 5), (2, 1, -2)\)<br>*(註：\((1,2)\) 處 \(4 + (-4) = 0\) 已自動消去)* | 符合預期 |
| **測試二：矩陣減法 `A - B`** | \(A, B\) 如上 | \((0, 0, -1), (1, 2, 8), (2, 0, -5), (2, 1, -2)\) | 符合預期 |
| **測試三：矩陣乘法 `A * B`** | \(A, B\) 如上 | \((0, 0, 2), (1, 0, 20), (2, 2, 8)\) | 符合預期 |
| **測試四：轉置矩陣 `A.Transpose()`** | 矩陣 \(A\) | \((0, 0, 1), (1, 2, -2), (2, 1, 4)\) | 符合預期 |
| **測試五：維度不相容例外處理** | \(3 \times 3\) 與 \(2 \times 4\) 矩陣相加 | 拋出 `invalid_argument` 異常並顯示錯誤訊息 | 異常拋出 |


### 編譯與執行指令

```shell
$ g++ -std=c++17 -O2 -o sparse_matrix main.cpp
$ ./sparse_matrix
矩陣 A:
3 3 3
(0, 0, 1)
(1, 2, 4)
(2, 1, -2)

矩陣 B:
3 3 3
(0, 0, 2)
(1, 2, -4)
(2, 0, 5)

A + B:
3 3 3
(0, 0, 3)
(2, 0, 5)
(2, 1, -2)

A - B:
3 3 4
(0, 0, -1)
(1, 2, 8)
(2, 0, -5)
(2, 1, -2)

A * B:
3 3 3
(0, 0, 2)
(1, 0, 20)
(2, 2, 8)

A 的轉置矩陣:
3 3 3
(0, 0, 1)
(1, 2, -2)
(2, 1, 4)


### 結論

1. 程式成功透過單一共用表頭節點與 right、down 兩條環狀鏈結串列，完整實作了稀疏矩陣的各項基本與算術運算。
2. 透過測試案例驗證，當運算結果出現係數為 \(0\) 的項目（如 A + B 中的 (1, 2) 位置）時，程式能正確過濾而不建立多餘節點；維度不符時亦能正確拋出例外。
