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
