#include <iostream>
#include <cmath>
using namespace std;

template<class T> class Polynomial;
template<class T> class Chain;
template<class T> class ChainIterator;

template<class T>
class ChainNode {
    friend class Chain<T>;
    template<class U> friend class Polynomial;
    friend class ChainIterator<T>;
    T data;
    ChainNode* link;
    explicit ChainNode(const T& value) : data(value), link(nullptr) {}
};

template<class T>
class ChainIterator {
    ChainNode<T>* current;
public:
    explicit ChainIterator(ChainNode<T>* node) : current(node) {}
    const T& operator*() const { return current->data; }
    // 沿著 link 移到下一個節點。
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    bool operator!=(const ChainIterator& other) const {
        return current != other.current;
    }
};

template<class T>
class Chain {
    template<class U> friend class Polynomial;
    using Node = ChainNode<T>;
    // 同一種資料型別的串列共用回收區，程式結束時釋放。
    struct Available {
        Node* first = nullptr;
        ~Available() {
            while (first != nullptr) {
                Node* old = first;
                first = first->link;
                delete old;
            }
        }
    };
    inline static Available available;
    Node* head;
    Node* tail;
    int count = 0;

    // 優先拿回收區的節點，沒有可用節點才用 new。
    static Node* getNode(const T& value) {
        if (available.first == nullptr) return new Node(value);
        Node* node = available.first;
        node->data = value;
        available.first = node->link;
        return node;
    }

    Node* insertAfter(Node* previous, const T& value) {
        Node* node = getNode(value);
        node->link = previous->link;
        previous->link = node;
        if (previous == tail) tail = node;
        ++count;
        return node;
    }

    // 接過要刪除的節點，再把該節點放回回收區。
    void removeAfter(Node* previous) {
        Node* old = previous->link;
        previous->link = old->link;
        if (old == tail) tail = previous;
        old->link = available.first;
        available.first = old;
        --count;
    }

public:
    using iterator = ChainIterator<T>;

    // 空串列只有頭節點，先讓它指向自己。
    Chain() {
        head = getNode(T{});
        head->link = head;
        tail = head;
    }

    // 逐項複製，讓兩個物件各自有自己的節點。
    Chain(const Chain& other) : Chain() {
        for (iterator it = other.Begin(); it != other.End(); ++it) Append(*it);
    }

    Chain& operator=(const Chain& other) {
        if (this != &other) {
            Clear();
            for (iterator it = other.Begin(); it != other.End(); ++it) Append(*it);
        }
        return *this;
    }

    ~Chain() {
        // 尾節點接到回收區，整圈一次交回。
        tail->link = available.first;
        available.first = head;
    }

    // 資料節點交回回收區，保留頭節點供下次使用。
    void Clear() {
        if (count == 0) return;
        tail->link = available.first;
        available.first = head->link;
        head->link = head;
        tail = head;
        count = 0;
    }

    // Begin 指向第一項，走到 End 的頭節點就停止。
    iterator Begin() const { return iterator(head->link); }
    iterator End() const { return iterator(head); }
    int Size() const { return count; }

    void Append(const T& value) { insertAfter(tail, value); }

};

template<class T>
class Polynomial {
    struct Term {
        T coef;
        int exp;
    };
    Chain<Term> terms;

    void append(T coef, int exp) {
        if (coef != 0) terms.Append({coef, exp});
    }

    // 找到同次方就合併，否則插入到正確的位置。
    void addTerm(T coef, int exp) {
        if (coef == 0) return;

        auto previous = terms.head;
        auto current = previous->link;
        while (current != terms.head && current->data.exp > exp) {
            previous = current;
            current = current->link;
        }

        if (current == terms.head || current->data.exp != exp) {
            terms.insertAfter(previous, {coef, exp});
        } else {
            current->data.coef += coef;
            if (current->data.coef == 0) terms.removeAfter(previous);
        }
    }

    // 兩邊依指數往後比較，subtract 為 true 時做減法。
    Polynomial combine(const Polynomial& other, bool subtract) const {
        Polynomial result;
        auto a = terms.Begin();
        auto b = other.terms.Begin();
        while (a != terms.End() && b != other.terms.End()) {
            if ((*a).exp > (*b).exp) {
                result.append((*a).coef, (*a).exp);
                ++a;
            } else if ((*a).exp < (*b).exp) {
                result.append(subtract ? -(*b).coef : (*b).coef, (*b).exp);
                ++b;
            } else {
                T coef = subtract ? (*a).coef - (*b).coef : (*a).coef + (*b).coef;
                result.append(coef, (*a).exp);
                ++a;
                ++b;
            }
        }
        while (a != terms.End()) {
            result.append((*a).coef, (*a).exp);
            ++a;
        }
        while (b != other.terms.End()) {
            result.append(subtract ? -(*b).coef : (*b).coef, (*b).exp);
            ++b;
        }
        return result;
    }

public:
    Polynomial() = default;
    Polynomial(const Polynomial& other) : terms(other.terms) {}
    const Polynomial& operator=(const Polynomial& other) {
        terms = other.terms;
        return *this;
    }
    ~Polynomial() = default; // Chain 的解構函式會回收節點。

    Polynomial operator+(const Polynomial& other) const {
        return combine(other, false);
    }
    Polynomial operator-(const Polynomial& other) const {
        return combine(other, true);
    }
    // 每一項互相相乘，再交給 addTerm 合併同類項。
    Polynomial operator*(const Polynomial& other) const {
        Polynomial result;
        for (auto i = terms.Begin(); i != terms.End(); ++i) {
            const Term& a = *i;
            for (auto j = other.terms.Begin(); j != other.terms.End(); ++j) {
                const Term& b = *j;
                result.addTerm(a.coef * b.coef, a.exp + b.exp);
            }
        }
        return result;
    }
    float Evaluate(float x) const {
        double sum = 0;
        for (auto it = terms.Begin(); it != terms.End(); ++it) {
            const Term& term = *it;
            sum += term.coef * pow(static_cast<double>(x), term.exp);
        }
        return static_cast<float>(sum);
    }

    friend istream& operator>>(istream& in, Polynomial& p) {
        int n;
        if (!(in >> n)) return in;
        if (n < 0) {
            in.setstate(ios::failbit);
            return in;
        }
        // 全部讀取成功後才更新 p，避免輸入不完整時改掉原資料。
        Polynomial temp;
        int previous = 0;
        for (int i = 0; i < n; ++i) {
            T coef;
            int exp;
            if (!(in >> coef >> exp)) return in;
            if (exp < 0 || (i > 0 && exp >= previous)) {
                in.setstate(ios::failbit);
                return in;
            }
            temp.append(coef, exp);
            previous = exp;
        }
        p = temp;
        return in;
    }

    friend ostream& operator<<(ostream& out, const Polynomial& p) {
        out << p.terms.Size();
        for (auto it = p.terms.Begin(); it != p.terms.End(); ++it) {
            const Term& term = *it;
            out << ' ' << term.coef << ' ' << term.exp;
        }
        return out;
    }
};

int main() {
    Polynomial<int> p, q;
    float x;
    if (!(cin >> p >> q >> x)) {
        cerr << "Invalid input.\n";
        return 1;
    }
    cout << "P = " << p << '\n';
    cout << "Q = " << q << '\n';
    cout << "P + Q = " << p + q << '\n';
    cout << "P - Q = " << p - q << '\n';
    cout << "P * Q = " << p * q << '\n';
    cout << "P(" << x << ") = " << p.Evaluate(x) << '\n';
    cout << "Q(" << x << ") = " << q.Evaluate(x) << '\n';
    return 0;
}


