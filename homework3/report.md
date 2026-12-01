# 41241131

張廷幃 作業三：環狀鏈結串列與多項式

## 解題說明

### 問題描述

這次要實作 `ChainNode<T>`、`Chain<T>`、`ChainIterator<T>` 和 `Polynomial<T>`。每個多項式的項目各占一個節點，記錄整數係數、指數和下一個節點的位置。

### 解題策略

1. 串列有一個不存放多項式項目的頭節點。空串列的頭節點指向自己，有資料時則由最後一個節點指回頭節點。`Begin()` 指向第一項，`End()` 指向頭節點。空串列的兩者相同。
2. 輸入和輸出都用「項數，接著每項的係數、指數」。例如 `2 3 2 -1 0` 代表 $3x^2-1$，指數要由大到小。程式會讀完指定的項數，也會檢查零係數項的指數順序。係數為 0 的項不存入串列，因此輸出開頭是非零項數。零多項式輸出 `0`。
3. 加法和減法用兩個迭代器往後走。指數不同時先處理較大的項，指數相同時合併係數。減法遇到只有 Q 有的項要改變符號。某一邊走完後，還要處理另一邊的剩餘項。係數為 0 的項不存入答案。
4. 乘法用兩層迴圈，係數相乘、指數相加，再插入答案串列。遇到相同指數就合併。例如 $(x+1)(x-1)$ 展開後的 $-x$ 和 $x$ 會抵消，剩下 $x^2-1$。
5. 代入求值時，用 `pow` 算出每項的次方，乘上係數後加總。

## 程式實作

`src/main.cpp` 使用 `Polynomial<int>`。主程式輸入 P、Q 和代入值 x，輸出兩個多項式、加減乘結果及代入結果。複製時逐項建立自己的串列。指定運算子依題目回傳 `const Polynomial&`。執行 `p = q` 時會更新 `p` 的串列，因此函式尾端不加 `const`。

```cpp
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
```

## 效能分析

令 P、Q 各有 $m$、$n$ 項，$r$ 是乘法過程中結果串列同時存放的最多項數。

### 時間複雜度

1. 輸入 $k$ 項時，逐項讀取並接到尾端，再複製到原物件，時間為 $O(k+1)$。
2. 加法和減法各走過兩串列一次，時間為 $O(m+n+1)$。
3. 乘法有 $mn$ 個配對，每次插入最多搜尋 $r$ 項，時間為 $O(1+m+mn(r+1))$。兩式都非零時，因為 $r$ 最多為 $mn$，所以最壞時間上界為 $O((mn)^2)$。
4. 求值會呼叫 $m$ 次 `pow`。將固定大小數值的 `pow` 視為固定成本時，時間為 $O(m+1)$。
5. 輸出或複製一個有 $t$ 項的多項式，需要走訪各項，時間為 $O(t+1)$。解構時將整串接到回收區，時間為 $O(1)$。

### 空間複雜度

1. 輸入的暫存物件需要 $O(k+1)$ 個節點。
2. 加減法結果最多使用 $m+n+1$ 個節點，包含頭節點。
3. 乘法結果最多使用 $r+1$ 個節點。
4. 求值只使用固定數量的變數，額外空間為 $O(1)$。複製一個有 $t$ 項的多項式，需要 $t+1$ 個節點，空間為 $O(t+1)$。
5. 回收區保留尚未重用的節點，程式結束時才釋放。

## 測試與驗證

### 編譯與執行指令

測試環境為 Visual Studio 2022、C++17。

```shell
$ cl /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 src/main.cpp /Fe:polynomial.exe
$ .\polynomial.exe
3 3 2 2 1 1 0
2 1 1 -1 0
2
P = 3 3 2 2 1 1 0
Q = 2 1 1 -1 0
P + Q = 2 3 2 3 1
P - Q = 3 3 2 1 1 2 0
P * Q = 4 3 3 -1 2 -1 1 -1 0
P(2) = 17
Q(2) = 1
```

### 測試案例

| 測試案例 | 輸入 | 預期輸出 | 實際輸出 |
| --- | --- | --- | --- |
| 測試一：一般運算 | P = 3x² + 2x + 1，Q = x − 1，x = 2 | 和 3x² + 3x，差 3x² + x + 2，積 3x³ − x² − x − 1，求值 17、1 | 與預期相同，完整輸出見下方 |
| 測試二：零多項式 | `0 0 0` | 和、差、積及求值均為 0 | 和、差、積及求值均為 0 |
| 測試三：同類項相消 | `2 1 1 1 0 2 1 1 -1 0 -1` | 積 `2 1 2 -1 0`，求值 0、-2 | 積 `2 1 2 -1 0`，求值 0、-2 |
| 測試四：指數順序錯誤 | `2 1 0 1 1 0 1` | `Invalid input.`，結束代碼 1 | `Invalid input.`，結束代碼 1 |
| 測試五：資料不足 | `2 1 2` | `Invalid input.`，結束代碼 1 | `Invalid input.`，結束代碼 1 |
| 測試六：輸入含零係數 | `2 3 2 0 0`，`0`，`2` | P 為 `1 3 2`，P(2) 為 12 | P 為 `1 3 2`，P(2) 為 12 |

**測試一：一般運算**

輸入：

```text
3 3 2 2 1 1 0
2 1 1 -1 0
2
```

實際輸出：

```text
P = 3 3 2 2 1 1 0
Q = 2 1 1 -1 0
P + Q = 2 3 2 3 1
P - Q = 3 3 2 1 1 2 0
P * Q = 4 3 3 -1 2 -1 1 -1 0
P(2) = 17
Q(2) = 1
```

**測試二：零多項式**

輸入：

```text
0
0
0
```

實際輸出：

```text
P = 0
Q = 0
P + Q = 0
P - Q = 0
P * Q = 0
P(0) = 0
Q(0) = 0
```

**測試三：同類項相消**

輸入：

```text
2 1 1 1 0
2 1 1 -1 0
-1
```

實際輸出：

```text
P = 2 1 1 1 0
Q = 2 1 1 -1 0
P + Q = 1 2 1
P - Q = 1 2 0
P * Q = 2 1 2 -1 0
P(-1) = 0
Q(-1) = -2
```

**測試四：指數順序錯誤**

輸入：

```text
2 1 0 1 1
0
1
```

實際輸出：

```text
Invalid input.
```

**測試五：資料不足**

輸入：

```text
2 1 2
```

實際輸出：

```text
Invalid input.
```

測試五在輸入後結束輸入串流，模擬資料不足。

**測試六：輸入含零係數**

輸入：

```text
2 3 2 0 0
0
2
```

預期 P 只剩 $3x^2$，代入 2 得到 12。

實際輸出：

```text
P = 1 3 2
Q = 0
P + Q = 1 3 2
P - Q = 1 3 2
P * Q = 0
P(2) = 12
Q(2) = 0
```

### 結論

六組測試結果都與預期相同，包含一般運算、零多項式、同類項相消、錯誤輸入與零係數的處理。

## 效能量測

以 `/O2` 編譯，用 PowerShell 的 `Measure-Command` 測量。P 和 Q 都有 $n$ 項，係數都是 1，指數由 $n-1$ 降到 0，代入 1。每組先跑一次，再量五次取平均。

```powershell
foreach ($n in 10, 100, 500) {
    $poly = "$n"
    for ($i = $n - 1; $i -ge 0; $i--) {
        $poly += " 1 $i"
    }
    $data = @($poly, $poly, "1")
    $data | .\polynomial.exe | Out-Null
    $total = 0
    for ($i = 0; $i -lt 5; $i++) {
        $time = Measure-Command { $data | .\polynomial.exe | Out-Null }
        "{0:F2} 毫秒" -f $time.TotalMilliseconds
        $total += $time.TotalMilliseconds
    }
    "{0} 項，平均 {1:F2} 毫秒" -f $n, ($total / 5)
}
```

以下為改寫走訪語法前，用自己的電腦測得的時間，單位為毫秒。

```text
P、Q 項數    第1次   第2次   第3次   第4次   第5次   平均
各10項    18.35   9.45   8.79   7.91   8.06  10.51
各100項    9.97   9.51  10.12   9.37   9.84   9.76
各500項  163.93 162.91 163.63 162.41 162.24 163.02
```

10 項的第一次量測較久，仍計入平均。10 項和 100 項的平均時間接近，500 項的五次結果都明顯較久。這是包含啟動、傳入資料、運算和產生輸出的總時間，無法單獨看出乘法用了多久。

## 申論及開發報告

### 心得討論

作業二插入一項時，後面的陣列資料可能要一起移動。這次改用串列，找到位置後把連結接好就行。乘法還是得一項一項找位置，500 項的測試就比前兩組花更多時間。

一開始比較容易搞混的是頭節點。它不是多項式的一項，走到它就該停。空串列也是同樣的判斷，因為頭節點一開始就指向自己。

乘法算出一項後，就用迴圈往下找。有同次方就相加，抵消成 0 就把節點移掉。移掉的節點先留著，下次要插入時可以再用。

輸入先放進暫存物件，讀完再更新，少打一項就能保留原資料。這份程式使用整數，測資的係數和指數運算要在 int 的範圍內。

