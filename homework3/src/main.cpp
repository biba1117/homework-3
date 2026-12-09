#include <iostream> // 使用標準輸入與輸出
#include <cmath> // 使用 pow 次方函式
using namespace std; // 使用標準函式庫名稱時省略 std::

template<class T> class Chain; // 先宣告 Chain 模板，供後面的友元宣告使用
template<class T> class ChainIterator; // 先宣告迭代器模板
template<class T> class AvailableList; // 先宣告節點回收模板

template<class T> // T 代表可替換的資料型別
class ChainNode { // 定義鏈結串列的節點
    friend class Chain<T>; // 允許 Chain 存取私有成員
    friend class AvailableList<T>; // 允許回收池存取私有成員
    friend class ChainIterator<T>; // 允許迭代器讀取資料與連結
private: // 以下成員供類別內部使用
    T data; // 儲存節點的資料
    ChainNode<T>* link; // 指向下一個節點
public: // 以下功能可由外部使用
    ChainNode(const T& value = T()) : data(value), link(0) {} // 初始化節點資料，下一個節點先設為空
}; // 結束類別或結構的定義

template<class T> // T 代表可替換的資料型別
class ChainIterator { // 定義走訪串列的迭代器
    friend class Chain<T>; // 允許 Chain 存取私有成員
    friend class AvailableList<T>; // 允許回收池存取私有成員
private: // 以下成員供類別內部使用
    ChainNode<T>* current; // 記錄迭代器目前指向的節點
public:
    ChainIterator(ChainNode<T>* p = 0) : current(p) {}
    T& operator*() const { return current->data; } // 取得目前節點資料的參考
    T* operator->() const { return &current->data; }
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        ++(*this);
        return old;
    }
    bool operator==(const ChainIterator& b) const { return current == b.current; }
    bool operator!=(const ChainIterator& b) const { return current != b.current; }
};

template<class T>
class AvailableList { // 定義可重複使用節點的回收池
private:
    ChainNode<T>* first;
public:
    AvailableList() : first(0) {}
    AvailableList(const AvailableList&) = delete;
    AvailableList& operator=(const AvailableList&) = delete;
    ~AvailableList() { // 回收池結束使用時釋放保留的節點
        while (first != 0) {
            ChainNode<T>* next = first->link;
            delete first;
            first = next;
        }
    }
    static AvailableList& GetList() { // 取得這個 T 型別共用的回收池
        static AvailableList available;
        return available;
    }
    ChainNode<T>* GetNode(const T& value) { // 取得一個節點並放入指定資料
        if (first == 0) return new ChainNode<T>(value);
        ChainNode<T>* p = first;
        p->data = value;
        first = first->link;
        p->link = 0;
        return p;
    }

    void GetBack(ChainNode<T>* start, ChainNode<T>* last) { // 把一整段節點交回回收池
        last->link = first;
        first = start;
    }
};
template<class T>
class Chain { // 定義有表頭的環狀鏈結串列
private:
    ChainNode<T>* header;
    ChainNode<T>* last;
public:
    typedef ChainIterator<T> iterator;
    Chain() {
        header = new ChainNode<T>;
        header->link = header;
        last = header;
    }
    Chain(const Chain& b) : Chain() { // 先建立空串列，再複製 b 的各項
        for (iterator it = b.Begin(); it != b.End(); ++it)
            PushBack(*it);
    }
    Chain& operator=(const Chain& b) {
        if (this != &b) {
            Chain temp(b);
            Swap(temp);
        }
        return *this;
    }
    ~Chain() {
        Clear();
        delete header;
    }
    void Swap(Chain& b) { // 交換兩個串列的表頭與尾端指標
        ChainNode<T>* p = header;
        header = b.header;
        b.header = p;
        p = last;
        last = b.last;
        b.last = p;
    }
    void Clear() { // 清空串列，但保留表頭
        if (header->link != header)
            AvailableList<T>::GetList().GetBack(header->link, last);
        header->link = header;
        last = header;
    }
    void PushBack(const T& value) { // 在串列尾端加入一筆資料
        ChainNode<T>* p = AvailableList<T>::GetList().GetNode(value);
        p->link = header;
        last->link = p;
        last = p;
    }
    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }
};

template<class T>
struct Term {
    T coef;
    int exp;
    Term(T c = T(), int e = 0) : coef(c), exp(e) {}
};

template<class T>
class Polynomial { // 定義多項式模板類別
private:
    Chain<Term<T> > list;
    typedef typename Chain<Term<T> >::iterator iterator;


    void AddTerm(T coef, int exp) { // 加入一項，同時排序並合併相同指數
        if (coef == T()) return;
        Chain<Term<T> > result;
        bool added = false;
        for (iterator it = list.Begin(); it != list.End(); ++it) {
            if (!added && exp > it->exp) {
                result.PushBack(Term<T>(coef, exp));
                added = true;
            }
            if (!added && exp == it->exp) {
                T sum = it->coef + coef;
                if (sum != T()) result.PushBack(Term<T>(sum, exp));
                added = true;
            } else result.PushBack(*it);
        }
        if (!added) result.PushBack(Term<T>(coef, exp));
        list.Swap(result);
    }
public:
    Polynomial() {}
    Polynomial(const Polynomial& b) : list(b.list) {} // 透過 Chain 的複製建構子逐項複製
    const Polynomial& operator=(const Polynomial& b) {
        if (this != &b) list = b.list;
        return *this;
    }
    ~Polynomial() {}

    Polynomial operator+(const Polynomial& b) const { // 計算目前多項式加上 b
        Polynomial result(*this);
        for (iterator it = b.list.Begin(); it != b.list.End(); ++it)
            result.AddTerm(it->coef, it->exp);
        return result;
    }
    Polynomial operator-(const Polynomial& b) const { // 計算目前多項式減去 b
        Polynomial result(*this);
        for (iterator it = b.list.Begin(); it != b.list.End(); ++it)
            result.AddTerm(-it->coef, it->exp);
        return result;
    }
    Polynomial operator*(const Polynomial& b) const { // 計算目前多項式乘以 b
        Polynomial result;
        for (iterator i = list.Begin(); i != list.End(); ++i)
            for (iterator j = b.list.Begin(); j != b.list.End(); ++j)
                result.AddTerm(i->coef * j->coef, i->exp + j->exp);
        return result;
    }
    float Evaluate(float x) const { // 計算多項式代入 x 的值
        float sum = 0;
        for (iterator it = list.Begin(); it != list.End(); ++it)
            sum += (float)(it->coef * pow(x, it->exp));
        return sum;
    }
    friend istream& operator>>(istream& in, Polynomial& p) { // 定義多項式的輸入運算子
        int n;
        if (!(in >> n)) return in;
        if (n < 0) { in.setstate(ios::failbit); return in; }
        Polynomial temp;
        int previous = 0;
        for (int i = 0; i < n; i++) {
            T coef;
            int exp;
            if (!(in >> coef >> exp)) return in;
            if (exp < 0 || coef == T() || (i > 0 && exp >= previous)) {
                in.setstate(ios::failbit);
                return in;
            }
            temp.list.PushBack(Term<T>(coef, exp));
            previous = exp;
        }
        p.list.Swap(temp.list);
        return in;
    }
    friend ostream& operator<<(ostream& out, const Polynomial& p) { // 定義多項式的輸出運算子
        int n = 0;
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it) n++;
        out << n;
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it)
            out << ' ' << it->coef << ' ' << it->exp;
        return out;
    }
};

int main() { // 程式從這裡開始執行
    Chain<int> x; // 建立整數串列，示範迭代器
    x.PushBack(10); // 在尾端加入 10
    x.PushBack(20); // 在尾端加入 20
    Chain<int>::iterator xHere = x.Begin(); // 取得第一個節點的位置
    Chain<int>::iterator xEnd = x.End();
    cout << "Chain: ";
    for (; xHere != xEnd; ++xHere) cout << *xHere << ' ';
    cout << endl;

    Polynomial<int> A, B;
    cout << "輸入 A（項數，接著依指數遞減輸入係數 指數）：\n";
    if (!(cin >> A)) { cout << "輸入錯誤\n"; return 1; }
    cout << "輸入 B：\n";
    if (!(cin >> B)) { cout << "輸入錯誤\n"; return 1; }
    cout << "A = " << A << endl;
    cout << "B = " << B << endl;
    cout << "A + B = " << A + B << endl;
    cout << "A - B = " << A - B << endl;
    cout << "A * B = " << A * B << endl;

    Polynomial<int> C(A);
    Polynomial<int> D;
    D = B;
    cout << "複製 A = " << C << endl;
    cout << "指定 B = " << D << endl;
    float value;
    cout << "輸入 x：\n";
    if (!(cin >> value)) return 1;
    cout << "A(" << value << ") = " << A.Evaluate(value) << endl;
    cout << "B(" << value << ") = " << B.Evaluate(value) << endl;
    return 0;
}

