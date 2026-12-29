# 41241131

張廷幃 作業四：稀疏矩陣

## 解題說明

### 問題描述

第 8 題要用課本這一節的鏈結串列來存稀疏矩陣，並完成第 6 題的 (a) 到 (i)。除了輸入、輸出和複製矩陣，還要能做加法、減法、乘法和轉置。

### 解題策略

1. 一個 m 列、n 行的矩陣用一個主節點記錄 m、n 和非零項數，另外建立 max(m, n) 個頭節點。第 i 列沿著 `right` 走，第 j 行沿著 `down` 走，最後都接回各自的頭節點。陣列 `h` 只存頭節點的位置。
2. 輸入已經照列排好，同一列的行號也由小到大。所以讀到一項時，可以直接接在該列的尾端。對同一行來說，後讀到的項目一定在比較下面，也能直接接在尾端。
3. 加減法跟上次合併多項式很像。這次先固定一列，再比較兩邊的行號。做 A − B 時，如果某個位置只有 B 有資料，就要把那一項的正負號反過來。
4. 乘法取 A 的第 i 列和 B 的第 j 行。A 的行號等於 B 的列號時才相乘，否則讓號碼較小的那邊往後走。整個內積算完才決定要不要存進答案。
5. 轉置時從第 0 行開始往下讀，把原來的行號當作新列號。這樣讀出來的順序剛好可以直接建立新矩陣。

### 節點連結

用測試一的 A 畫出來。P、Q、R 分別是 (0,0,2)、(0,1,3)、(1,0,-1)。圖中同一個字母代表同一個節點。

```text
A = [ 2  3 ]
    [-1  0 ]

next    主節點(2,2,3) → H0 → H1 → 主節點
right   H0 → P → Q → H0
        H1 → R → H1
down    H0 → P → R → H0
        H1 → Q → H1
```

第 6 題的簡化表示法改成兩條串列共用一個頭節點 H。同一個例子的連結如下。

```text
尺寸節點(2,2) → H
rowLink   H → P → Q → R → H
colLink   H → P → R → Q → H
```

例如要找第 1 行的第一項，第一種可以直接從 H1 往下走到 Q。第二種從 H 出發要先經過 P 和 R。

### 第 6 題的共用頭節點圖

課本圖 4.25 的矩陣 a 有 5 列、4 行，共有 6 個非零項。列號和行號都從 0 開始。A 到 F 是六個資料節點，H 是兩條串列共用的頭節點。

```text
       0   1   2   3
  0    2   0   0   0
  1    4   0   0   3
  2    0   0   0   0
  3    8   0   0   1
  4    0   0   6   0

尺寸節點 (5,4) → H
rowLink   H → A → B → C → D → E → F → H
colLink   H → A → B → D → F → C → E → H

節點   row  col  value   rowLink  colLink
 A      0    0      2       B        B
 B      1    0      4       C        D
 C      1    3      3       D        E
 D      3    0      8       E        F
 E      3    3      1       F        H
 F      4    2      6       H        C
```

例如 B 的值是 4，往右看，同一列的下一個非零項是 3，所以 B 的 rowLink 指向 C。往下看，中間隔了一列 0，下一個非零項是 8，所以 B 的 colLink 指向 D。

## 程式實作

`src/main.cpp` 的座標從 0 開始。第一行輸入列數和行數，之後每行輸入列號、行號和值。每個檔案存一個矩陣，空白行會跳過，一直讀到檔尾。鍵盤輸入兩個矩陣時，中間空一行，第二個矩陣打完再空一行。輸出只列出尺寸和非零項。

指定運算子會改變左邊的矩陣，所以保留題目的回傳型別 `const Matrix&`，函式最後省略 `const`。先檢查是不是自己指定給自己。如果是不同的矩陣，就用 `clear()` 回收原來的節點，再用 `copy()` 逐項複製。

```cpp
#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <stdexcept>
using namespace std;

class Matrix {
    struct Node {
        int row, col;
        long long value;
        Node *right, *down, *next;
    };
    static Node* available;
    static Node* getNode(int r, int c, long long v) {
        Node* p = available;
        if (p) available = p->right;
        else p = new Node;
        *p = {r, c, v, p, p, p};
        return p;
    }
    static void putNode(Node* p) {
        p->right = available;
        available = p;
    }

    Node* head;
    vector<Node*> h;
    int rows() const { return head->row; }
    int cols() const { return head->col; }

    vector<Node*> rowEnd, colEnd;

    // 照順序接在列尾和行尾。
    void append(int i, int j, long long v) {
        if (v == 0) return;
        Node* p = getNode(i, j, v);
        p->right = h[i];
        p->down = h[j];
        rowEnd[i]->right = p;
        colEnd[j]->down = p;
        rowEnd[i] = p;
        colEnd[j] = p;
        head->value++;
    }

    Matrix add(const Matrix& b, int sign) const {
        if (rows() != b.rows() || cols() != b.cols())
            throw invalid_argument("size mismatch");
        Matrix c(rows(), cols());
        for (int i = 0; i < rows(); ++i) {
            Node *p = h[i]->right, *q = b.h[i]->right;
            while (p != h[i] && q != b.h[i]) {
                if (p->col < q->col) {
                    c.append(i, p->col, p->value);
                    p = p->right;
                } else if (q->col < p->col) {
                    c.append(i, q->col, sign * q->value);
                    q = q->right;
                } else {
                    c.append(i, p->col, p->value + sign * q->value);
                    p = p->right;
                    q = q->right;
                }
            }
            // 其中一列走完，把另一列剩下的項目接上。
            while (p != h[i]) {
                c.append(i, p->col, p->value);
                p = p->right;
            }
            while (q != b.h[i]) {
                c.append(i, q->col, sign * q->value);
                q = q->right;
            }
        }
        return c;
    }

    void init(int r, int c) {
        if (r < 0 || c < 0) throw invalid_argument("negative size");
        h.resize(max(r, c));
        head = getNode(r, c, 0);
        Node* tail = head;
        for (Node*& p : h) {
            p = getNode(-1, -1, 0);
            tail->next = p;
            tail = p;
        }
        tail->next = head;
        rowEnd = h;
        colEnd = h;
    }

    void copy(const Matrix& a) {
        init(a.rows(), a.cols());
        for (int i = 0; i < rows(); i++) {
            Node* p = a.h[i]->right;
            while (p != a.h[i]) {
                append(i, p->col, p->value);
                p = p->right;
            }
        }
    }

    void clear() {
        // 同一個節點也在行串列裡，只沿著列回收一次。
        for (Node* start : h) {
            Node* p = start->right;
            while (p != start) {
                Node* next = p->right;
                putNode(p);
                p = next;
            }
            putNode(start);
        }
        putNode(head);
    }

public:
    Matrix(int r = 0, int c = 0) { init(r, c); }
    Matrix(const Matrix& a) { copy(a); }
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clear();
            copy(a);
        }
        return *this;
    }
    ~Matrix() { clear(); }

    static void release() {
        while (available) {
            Node* p = available;
            available = p->right;
            delete p;
        }
    }

    friend istream& operator>>(istream& in, Matrix& a) {
        int r, c;
        string line, extra;
        if (!getline(in >> ws, line)) return in;
        istringstream size(line);
        if (!(size >> r >> c) || r < 0 || c < 0 || size >> extra) {
            in.setstate(ios::failbit);
            return in;
        }
        Matrix temp(r, c);
        int prevRow = -1, prevCol = -1;
        while (!in.eof()) {
            if (!getline(in, line)) {
                if (in.bad() || !in.eof()) return in;
                in.clear(ios::eofbit);
                break;
            }
            if (line.find_first_not_of(" \t\r") == string::npos) continue;
            istringstream term(line);
            int i, j;
            long long v;
            if (!(term >> i >> j >> v) || term >> extra ||
                i < 0 || i >= r || j < 0 || j >= c ||
                i < prevRow || (i == prevRow && j <= prevCol)) {
                in.setstate(ios::failbit);
                return in;
            }
            prevRow = i;
            prevCol = j;
            temp.append(i, j, v);
        }
        a = temp;
        return in;
    }
    friend ostream& operator<<(ostream& os, const Matrix& a) {
        os << a.rows() << ' ' << a.cols() << '\n';
        for (int i = 0; i < a.rows(); ++i)
            for (Node* p = a.h[i]->right; p != a.h[i]; p = p->right)
                os << i << ' ' << p->col << ' ' << p->value << '\n';
        return os;
    }
    Matrix operator+(const Matrix& b) const { return add(b, 1); }
    Matrix operator-(const Matrix& b) const { return add(b, -1); }

    Matrix operator*(const Matrix& b) const {
        if (cols() != b.rows()) throw invalid_argument("size mismatch");
        Matrix c(rows(), b.cols());
        for (int i = 0; i < rows(); ++i) {
            if (h[i]->right == h[i]) continue;
            for (int j = 0; j < b.cols(); ++j) {
                Node *p = h[i]->right, *q = b.h[j]->down;
                long long sum = 0;
                while (p != h[i] && q != b.h[j]) {
                    if (p->col < q->row) p = p->right;
                    else if (p->col > q->row) q = q->down;
                    else {
                        sum += p->value * q->value;
                        p = p->right;
                        q = q->down;
                    }
                }
                c.append(i, j, sum);
            }
        }
        return c;
    }
    Matrix Transpose() const {
        Matrix t(cols(), rows());
        for (int j = 0; j < cols(); ++j)
            for (Node* p = h[j]->down; p != h[j]; p = p->down)
                t.append(j, p->row, p->value);
        return t;
    }
};

Matrix::Node* Matrix::available = nullptr;

void calculate(const Matrix& a, const Matrix& b) {
    cout << "A\n" << a << "B\n" << b;
    try {
        Matrix sum = a + b, diff = a - b;
        cout << "A + B\n" << sum << "A - B\n" << diff;
    } catch (const invalid_argument&) {
        cout << "A + B, A - B: size mismatch\n";
    }
    try {
        Matrix product = a * b;
        cout << "A * B\n" << product;
    } catch (const invalid_argument&) {
        cout << "A * B: size mismatch\n";
    }
    cout << "Transpose(A)\n" << a.Transpose() << "Transpose(B)\n" << b.Transpose();
}

// 鍵盤輸入用空行分隔兩個矩陣，檔案則由 operator>> 讀到 EOF。
bool readBlock(istream& in, Matrix& a) {
    string line, block;
    while (getline(in, line)) {
        if (line.find_first_not_of(" \t\r") == string::npos) {
            if (!block.empty()) break;
        } else {
            block += line + '\n';
        }
    }
    istringstream data(block);
    return bool(data >> a);
}

bool run(int argc, char** argv) {
    Matrix a, b;
    if (argc == 3) {
        ifstream f(argv[1]), g(argv[2]);
        if (!(f >> a) || !(g >> b)) return false;
    } else if (argc == 1) {
        if (!readBlock(cin, a) || !readBlock(cin, b)) return false;
    } else {
        return false;
    }
    calculate(a, b);
    return true;
}

int main(int argc, char** argv) {
    bool ok = run(argc, argv);
    Matrix::release();
    if (!ok) {
        cerr << "Invalid input\n";
        return 1;
    }
    return 0;
}
```

## 效能分析

### 時間複雜度

A 有 m 列、n 行，非零項數為 a，B 的非零項數為 b。乘法時 B 有 n 列、p 行。令 h = max(m, n)，d 是指定前左邊矩陣的頭節點數和非零項數總和。以下假設輸入只列非零項。

| 函式 | 本次實作的時間上限 | 原因 |
| --- | --- | --- |
| (a) 輸入 | O(h + a + d) | 建頭節點、逐項接入，最後回收舊資料 |
| (b) 輸出 | O(m + a) | 每列看一次，每項印一次 |
| (c) 複製建構 | O(h + a) | 重新建立兩個方向的連結 |
| (d) 指定 | O(h + a + d) | 回收舊資料後再複製，自己指定給自己只需 O(1) |
| (e) 解構 | O(h + a) | 沿著 right 回收資料及頭節點 |
| (f)、(g) 加減 | O(h + a + b) | 每列的兩個指標都只往後移 |
| (h) 乘法 | O(m + n + p + mp + pa + mb) | A 每列最多讀 p 次，B 每行最多讀 m 次 |
| (i) 轉置 | O(h + a) | 依行走訪，每項接入一次 |

第 6 題若用共用頭節點，輸出、複製、解構和轉置都可以在 O(a + 1) 完成。指定再加上回收舊項的時間。輸入和加減若用 n 組暫存指標分別接好各行，最後串成一圈，建立結果分別要 O(n + a) 和 O(n + a + b)。乘法也可以先記下每列、每行的起點，這樣內積的時間上限跟上表相同。差別在於這些起點要另外找一次。

### 空間複雜度

本次矩陣占 O(h + a)，其中 rowEnd 和 colEnd 用 O(h) 記錄尾端。加減法的答案最多有 a + b 項，乘法最多有 mp 項。共用頭節點的表示法平常只占 O(a + 1)。如果有一萬列卻只有兩項，兩種存法光是頭節點的數量就差了 9999 個。回收區保留用過的節點供下次使用，程式結束才釋放。

## 測試與驗證

### 編譯與執行指令

在 Visual Studio 2022 的開發人員命令提示字元中，切到 homework4 目錄。

```shell
cl /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 src/main.cpp /Fe:matrix.exe
.\matrix.exe
```

若每個矩陣各存一個檔案，也可以執行 `.\matrix.exe A.txt B.txt`。

### 測試案例

#### 測試一、同位置相加後抵消

輸入

```text
2 2
0 0 2
0 1 3
1 0 -1

2 2
0 0 -2
1 0 4
1 1 5

```

輸出

```text
A
2 2
0 0 2
0 1 3
1 0 -1
B
2 2
0 0 -2
1 0 4
1 1 5
A + B
2 2
0 1 3
1 0 3
1 1 5
A - B
2 2
0 0 4
0 1 3
1 0 -5
1 1 -5
A * B
2 2
0 0 8
0 1 15
1 0 2
Transpose(A)
2 2
0 0 2
0 1 -1
1 0 3
Transpose(B)
2 2
0 0 -2
0 1 4
1 1 5
```

左上角相加是 2 + (−2) = 0，所以和只剩三項。相乘時同一格算的是 2 × (−2) + 3 × 4 = 8。

#### 測試二、長方形矩陣相乘

輸入

```text
2 3
0 0 1
0 2 2

3 2
0 1 6
2 1 -3

```

輸出

```text
A
2 3
0 0 1
0 2 2
B
3 2
0 1 6
2 1 -3
A + B, A - B: size mismatch
A * B
2 2
Transpose(A)
3 2
0 0 1
2 0 2
Transpose(B)
2 3
1 0 6
1 2 -3
```

兩個矩陣大小不同，不能加減。乘積第 0 列第 1 行是 1 × 6 + 2 × (−3) = 0，另外三格也都是 0，所以只印出 2 2。

#### 測試三、零矩陣減去非零矩陣

輸入

```text
2 3

2 3
1 2 7

```

輸出

```text
A
2 3
B
2 3
1 2 7
A + B
2 3
1 2 7
A - B
2 3
1 2 -7
A * B: size mismatch
Transpose(A)
3 2
Transpose(B)
3 2
2 1 7
```

A 沒有非零項，A − B 只剩 (1,2,−7)。B 轉置後變成 3 列 2 行，7 的位置也換成 (2,1)。

### 結論

把測試一的 A、B 分開存檔，在三元組之間插入空白行，A 的最後一筆不換行直接結束。程式仍讀到 A 的最後一項 (1,0,−1)，各項運算結果也和測試一相同。

另外用二維陣列算了 1000 組隨機資料，列數和行數從 1 到 8。加減法把原矩陣的列順序倒過來當第二個矩陣，乘法另外產生符合尺寸的矩陣。逐項比對加、減、乘和轉置的輸出，結果都相同。複製和指定後再改原矩陣，副本也保留原來的值。

## 效能量測

兩個矩陣都用對角線為 2 的方陣。每列只有一項，所以項數剛好等於邊長。用 PowerShell 各跑五次，單位為毫秒。

```powershell
foreach ($n in 100,500,1000) {
    $data = @("$n $n") + @(for ($i=0; $i -lt $n; $i++) { "$i $i 2" })
    $data | Set-Content diag.txt -Encoding ascii
    $times = 1..5 | ForEach-Object {
        (Measure-Command { .\matrix.exe diag.txt diag.txt > $null }).TotalMilliseconds
    }
    "$n " + (($times | ForEach-Object { "{0:F2}" -f $_ }) -join " ") + (" {0:F2}" -f ($times | Measure-Object -Average).Average)
}
```

```text
邊長 第1次 第2次 第3次 第4次 第5次 平均
100 23.40 14.10 15.40 13.55 15.80 16.45
500 20.83 16.98 16.61 19.31 24.72 19.69
1000 27.89 22.57 22.93 20.83 25.47 23.94
```

邊長從 100 增加到 500，平均多了 3.24 毫秒。從 500 增加到 1000，又多了 4.25 毫秒。這裡連程式啟動、讀檔和輸出一起計時，不能直接拿平均時間當成乘法的時間。

## 申論及開發報告

### 心得討論

上次做多項式時，一個節點只有一條 link。這次畫圖時，P 往右會到 Q，往下會到 R。要是回收完一列又照著行走一次，P 就會被回收兩次。所以解構時我只走 right，down 留給乘法和轉置用。

測試二的答案只印出尺寸，光看輸出很難分辨是沒算到，還是算完剛好等於 0。把第二行的 −3 改成 −2，原本抵消的那一格就應該剩下 2。這樣只改一個數字，就能檢查程式有沒有把兩個乘積都算進去。

這次的乘法還有可以改的地方。以量測的 1000 階對角矩陣來說，答案只有 1000 項，程式卻要配對 100 萬次。可以改成遇到 A 的非零項 (i,k) 時，只去找 B 的第 k 列，把乘積累加到答案的第 i 列。這樣就能少做很多空的配對。程式的值用 long long，乘積和累加過程都要在它的範圍內。
