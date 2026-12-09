# 41343146

作業三

## 解題說明

使用有表頭節點的環狀鏈結串列儲存整數係數多項式，實作加、減、乘、代入求值及輸入輸出。

### 解題策略

1. ChainNode 儲存資料和下一個節點的指標。
2. Chain 使用表頭節點，最後一個節點指回表頭。空串列的表頭指向自己。
3. ChainIterator 提供取值、往下一項和比較功能，使用 Begin 與 End 走訪串列。
4. Polynomial 的每項包含係數與指數，用 Chain 儲存，依指數由大到小排列。
5. AddTerm 合併相同指數，係數抵銷時不保留該項。
6. 加減法逐項加入結果，乘法將各項配對，係數相乘、指數相加。
7. 複製建構子與指定運算子複製所有節點，讓物件各自擁有自己的串列。
8. AvailableList 儲存回收節點，新增項目時先取回來使用。清空與解構時把資料節點交回可用串列，程式結束時釋放回收的節點；表頭由各串列自行刪除。

輸入與輸出皆使用「項數 係數 指數 …」。輸入係數不可為 0，指數必須非負且嚴格遞減。零多項式輸入 0。計算使用 int，測試資料須避免係數、指數運算超出 int 範圍。

## 程式實作

### src/header.h
```cpp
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



```

### src/main.cpp

```cpp
#include "header.h" // 引入串列與多項式類別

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

```

## 效能分析

設 A 有 n 項，B 有 m 項，r 是乘法過程中最多儲存的結果項數，r ≤ nm。空間包含結果串列。

| 操作 | 時間複雜度 | 空間複雜度 |
| --- | --- | --- |
| PushBack | O(1) | O(1) |
| 迭代器取值、遞增與比較 | O(1) | O(1) |
| AddTerm | O(k+1) | O(k+1) |
| 加法、減法 | O(n + m(n+m+1)) | O(n+m+1) |
| 乘法 | O(n + nm(r+1)) | O(r+1) |
| Evaluate | O(n)，將 pow 視為固定成本 | O(1) |
| 輸入、輸出 | O(n+1) | 輸入 O(n+1)，輸出 O(1) |
| 複製、指定 | O(n+1)，指定另含原串列釋放成本 | O(n+1) |
| 清空、解構 | O(1)，將整段資料節點交回可用串列 | O(1)，回收池另保留節點 |

AddTerm 會建立整理後的串列，因此每次加入可能走訪並複製原有的 k 項。

AvailableList 取回單一節點及交回整段節點皆為 O(1)。回收池保留尚未使用的節點，空間與曾經配置的節點數有關，程式結束時以 O(a) 時間釋放池中的 a 個節點。表格的空間不包含這些保留節點。

## 測試與驗證


### 測試

輸入：

```text
3 3 2 2 1 1 0
2 1 1 -1 0
2
```

主要輸出：

```text
Chain: 10 20
A = 3 3 2 2 1 1 0
B = 2 1 1 -1 0
A + B = 2 3 2 3 1
A - B = 3 3 2 1 1 2 0
A * B = 4 3 3 -1 2 -1 1 -1 0
複製 A = 3 3 2 2 1 1 0
指定 B = 2 1 1 -1 0
A(2) = 17
B(2) = 1
```



### 結論

1. 環狀串列可正確儲存與走訪多項式，表頭作為結束位置。
2. 範例的加、減、乘與求值結果符合手算，抵銷的項也能移除。

## 心得討論

這次做的鏈結串列跟之前的動態陣列不同，每筆資料都是一個獨立節點，而且最後一個節點要接回表頭，所以在跑資料的時候要特別注意，不然很容易變成無限迴圈。

複製物件時如果只複製指標，兩個物件就會用到同一組節點，這樣改一邊另一邊也會被改到。所以我是把資料一個一個複製過去，讓兩個物件各自擁有自己的節點。物件刪除時，再把節點放回 AvailableList。

合併串列的部分目前是先建立新串列來做，雖然會多花一些複製資料的時間，但程式比較好寫也比較容易除錯。之後如果想再優化，可以直接改節點連線，效率應該會更好。


