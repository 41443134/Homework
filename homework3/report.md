# 41443134

作業

## 解題說明

本題要求使用Polynomial搭配帶有標頭節點的環狀鏈結串列來表示與操作整數係數的單變數多項式，並實作可用空間串列提升節點回收效率。

### 解題策略

1. 資料結構設計:
   定義 Term結構儲存單一項的係數coef與指數exp。
   依序實作模板類別 ChainNode<T>、Chain<T>與ChainIterator<T>，建立帶有標頭節點的環狀鏈結串列。
   實作 Available List，透過GetNode與RetCircularList回收不再使用的節點，減少動態配置與釋放記憶體的開銷。
2. 多項式運算與輸入輸出
   輸入與輸出>>、<<：輸出時依照係數正負號與指數大小常數項、一次項、高次項格式化為一般數學多項式形式。
   加減法：利用雙指標同步走訪兩個指數遞減的多項式，比較指數大小後合併同類項。
   乘法：使用雙層迴圈逐項相乘產生暫存多項式，再透過已實作的 + 運算子累加合併同類項。
   
## 程式實作

以下為主要程式碼：

```cpp
#include <iostream>
#include <cmath>
using namespace std;

struct Term {
    int coef;
    int exp;
    Term Set(int c, int e) {
        coef = c;
        exp = e;
        return *this;
    }
};

template <class T> class Chain;
template <class T> class ChainIterator;
class Polynomial;

template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class Polynomial;
private:
    T data;
    ChainNode<T>* link;
    static ChainNode<T>* av;

public:
    ChainNode(T element = T(), ChainNode<T>* next = NULL) {
        data = element;
        link = next;
    }

    static ChainNode<T>* GetNode(T element = T(), ChainNode<T>* next = NULL) {
        if (av != NULL) {
            ChainNode<T>* p = av;
            av = av->link;
            p->data = element;
            p->link = next;
            return p;
        }
        return new ChainNode<T>(element, next);
    }

    static void RetNode(ChainNode<T>*& x) {
        x->link = av;
        av = x;
        x = NULL;
    }

    static void RetCircularList(ChainNode<T>*& header) {
        if (header == NULL) return;
        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        last->link = av;
        av = header;
        header = NULL;
    }
};

template <class T>
ChainNode<T>* ChainNode<T>::av = NULL;

template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = NULL) {
        current = startNode;
    }

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }

    bool operator!=(const ChainIterator right) const { return current != right.current; }
    bool operator==(const ChainIterator right) const { return current == right.current; }
};

template <class T>
class Chain {
    friend class Polynomial;
private:
    ChainNode<T>* header;
    ChainNode<T>* last;

public:
    typedef ChainIterator<T> iterator;

    Chain() {
        header = ChainNode<T>::GetNode();
        header->link = header;
        last = header;
    }

    ~Chain() {
        ChainNode<T>::RetCircularList(header);
        last = NULL;
    }

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }

    void InsertBack(const T& e) {
        ChainNode<T>* newNode = ChainNode<T>::GetNode(e, header);
        last->link = newNode;
        last = newNode;
    }

    void Clear() {
        if (header->link != header) {
            last->link = ChainNode<T>::av;
            ChainNode<T>::av = header->link;
            header->link = header;
            last = header;
        }
    }
};

class Polynomial {
private:
    Chain<Term> poly;

public:
    Polynomial() {
        poly.header->data.Set(0, -1);
    }

    Polynomial(const Polynomial& a) {
        poly.header->data.Set(0, -1);
        for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    const Polynomial& operator=(const Polynomial& a) {
        if (this != &a) {
            poly.Clear();
            for (Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    ~Polynomial() {}

    friend istream& operator>>(istream& is, Polynomial& x) {
        x.poly.Clear();
        int n;
        if (!(is >> n)) return is;
        Term temp;
        for (int i = 0; i < n; i++) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                x.poly.InsertBack(temp.Set(c, e));
            }
        }
        return is;
    }

    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        bool isFirst = true;
        for (Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            int c = it->coef;
            int e = it->exp;
            if (c == 0) continue;

            if (!isFirst) {
                if (c > 0) {
                    os << " + ";
                } else {
                    os << " - ";
                    c = -c;
                }
            } else {
                if (c < 0) {
                    os << "-";
                    c = -c;
                }
                isFirst = false;
            }

            if (e == 0) {
                os << c;
            } else if (e == 1) {
                if (c == 1) os << "x";
                else os << c << "x";
            } else {
                if (c == 1) os << "x^" << e;
                else os << c << "x^" << e;
            }
        }
        if (isFirst) os << "0";
        return os;
    }

    Polynomial operator+(const Polynomial& b) const {
        Polynomial c;
        Chain<Term>::iterator ai = poly.Begin();
        Chain<Term>::iterator bi = b.poly.Begin();
        Term temp;

        while (ai != poly.End() && bi != b.poly.End()) {
            if (ai->exp == bi->exp) {
                int sum = ai->coef + bi->coef;
                if (sum != 0) {
                    c.poly.InsertBack(temp.Set(sum, ai->exp));
                }
                ++ai;
                ++bi;
            } else if (ai->exp > bi->exp) {
                c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
                ++ai;
            } else {
                c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
                ++bi;
            }
        }
        while (ai != poly.End()) {
            c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
            ++ai;
        }
        while (bi != b.poly.End()) {
            c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
            ++bi;
        }
        return c;
    }

    Polynomial operator-(const Polynomial& b) const {
        Polynomial c;
        Chain<Term>::iterator ai = poly.Begin();
        Chain<Term>::iterator bi = b.poly.Begin();
        Term temp;

        while (ai != poly.End() && bi != b.poly.End()) {
            if (ai->exp == bi->exp) {
                int diff = ai->coef - bi->coef;
                if (diff != 0) {
                    c.poly.InsertBack(temp.Set(diff, ai->exp));
                }
                ++ai;
                ++bi;
            } else if (ai->exp > bi->exp) {
                c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
                ++ai;
            } else {
                c.poly.InsertBack(temp.Set(-bi->coef, bi->exp));
                ++bi;
            }
        }
        while (ai != poly.End()) {
            c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
            ++ai;
        }
        while (bi != b.poly.End()) {
            c.poly.InsertBack(temp.Set(-bi->coef, bi->exp));
            ++bi;
        }
        return c;
    }

    Polynomial operator*(const Polynomial& b) const {
        Polynomial c;
        Term temp;
        for (Chain<Term>::iterator ai = poly.Begin(); ai != poly.End(); ++ai) {
            Polynomial partial;
            for (Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
                int newCoef = ai->coef * bi->coef;
                int newExp = ai->exp + bi->exp;
                if (newCoef != 0) {
                    partial.poly.InsertBack(temp.Set(newCoef, newExp));
                }
            }
            c = c + partial;
        }
        return c;
    }

    float Evaluate(float x) const {
        float ans = 0;
        for (Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            ans += it->coef * pow(x, it->exp);
        }
        return ans;
    }
};

int main() {
    Polynomial a, b;

    cin >> a >> b;

    cout << "a = " << a << endl;
    cout << "b = " << b << endl;

    Polynomial c = a;
    cout << "c (copy a) = " << c << endl;

    Polynomial d;
    d = b;
    cout << "d (assign b) = " << d << endl;

    cout << "a + b = " << a + b << endl;
    cout << "a - b = " << a - b << endl;
    cout << "a * b = " << a * b << endl;

    float x;
    cin >> x;
    cout << "a(" << x << ") = " << a.Evaluate(x) << endl;

    return 0;
}
```

## 效能分析
假設多項式A有m個非零項，多項式B有n個非零項：
1. 時間複雜度：
   多項式輸入輸出複製求值：需走訪串列所有節點一次，時間複雜度為O(n)。
   清空串列：透過last指標直接將整段串列接回 Available List，時間複雜度為O(1)。
   多項式加法與減法：雙指標各走訪A與B一次，時間複雜度為O(m + n)。
   多項式乘法：外層迴圈執行m次，每次產生長度為n的暫存多項式並與結果相加，時間複雜度為O(m^2 n)。
2. 空間複雜度：
   多項式加法 減法：結果多項式最多包含m+n個節點，空間複雜度為O(m + n)。
   多項式乘法：結果多項式最多包含mn個節點，空間複雜度為O(mn)。
   求值：僅使用常數個區域變數累計總和，空間複雜度為O(1)。


## 測試與驗證

### 測試案例
設定輸入多項式a = 2x^4 - 5x^2 + 輸入3 2 4 -5 2 1 0多項式b = 3x^2 + 4輸入2 3 2 4 0，以及代入求值x= 2

| 測試案例 | 輸入參數 $n$ | 預期輸出 | 實際輸出 |
|----------|--------------|----------|----------|
| 多項式輸入與輸出 $a$ | 3 2 4 -5 2 1 0 | 2x^4 - 5x^2 + 1 | 2x^4 - 5x^2 + 1 |
| 多項式輸入與輸出 $b$ | 2 3 2 4 0 | 3x^2 + 4 | 3x^2 + 4 |
| 複製建構子 (c = a) | Polynomial c = a; | 2x^4 - 5x^2 + 1 | 2x^4 - 5x^2 + 1 |
| 指派運算子 (d = b) | d = b; | 3x^2 + 4 | 3x^2 + 4 |
| 多項式加法 (a + b) | a + b | 2x^4 - 2x^2 + 5 | 2x^4 - 2x^2 + 5 |
| 多項式減法 (a - b) | a - b | 2x^4 - 8x^2 - 3 | 2x^4 - 8x^2 - 3 |
| 多項式乘法 (a * b) | a * b | 6x^6 - 7x^4 - 17x^2 + 4 | 6x^6 - 7x^4 - 17x^2 + 4 |
| 多項式求值 (a(2)) | x = 2 | 13 | 13 |
### 編譯與執行指令

```shell $ g++ -std=c++17 -o main main.cpp $ ./main 3 2 4 -5 2 1 0 2 3 2 4 0 a = 2x^4 - 5x^2 + 1 b = 3x^2 + 4 c (copy a) = 2x^4 - 5x^2 + 1 d (assign b) = 3x^2 + 4 a + b = 2x^4 - 2x^2 + 5 a - b = 2x^4 - 8x^2 - 3 a * b = 6x^6 - 7x^4 - 17x^2 + 4 2 a(2) = 13 
```

### 結論

1. 程式能正確建立帶有標頭節點的環狀鏈結串列，並支援多項式的輸入、數學格式輸出、複製、指派、加減乘及代入求值運算。
2. 當同類項相加減後係數抵銷為0時，程式能自動略過該項，維持多項式內部僅儲存非零項的精簡性。
3. 透過Available List回收釋放的節點，有效避免了頻繁呼叫delete造成的時間與記憶體碎片問題。
