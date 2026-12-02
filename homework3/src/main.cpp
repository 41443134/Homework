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
