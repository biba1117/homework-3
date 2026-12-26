# 41343146

作業三

## 解題說明

完成多項是加剪法。

### 解題策略

1. ChainNode 儲存資料和下一個節點的指標。
2. Chain 使用表頭節點，最後一個節點指回表頭。空串列的表頭指向自己。
3. ChainIterator 提供取值、往下一項和比較功能，使用 Begin 與 End 走訪串列。
4. Polynomial 的每項包含係數與指數，用 Chain 儲存，依指數由大到小排列。
5. AddTerm 合併相同指數，係數抵銷時不保留該項。
6. 加減法逐項加入結果，乘法將各項配對，係數相乘、指數相加。
7. 複製建構子與指定運算子複製所有節點，讓物件各自擁有自己的串列。
8. AvailableList 儲存回收節點，新增項目時先取回來使用。清空與解構時把資料節點交回可用串列，程式結束時釋放回收的節點；表頭由各串列自行刪除。

## 程式實作

### src/main.cpp
```cpp
#include <iostream>
#include <cmath>
using namespace std;

template<class T> class Chain;
template<class T> class ChainIterator;
template<class T> class AvailableList;

template<class T>
class ChainNode {
    friend class Chain<T>;
    friend class AvailableList<T>;
    friend class ChainIterator<T>;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(const T& value = T()) : data(value), link(0) {}
};

template<class T>
class ChainIterator {
    friend class Chain<T>;
    friend class AvailableList<T>;
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* p = 0) : current(p) {}
    T& operator*() const { return current->data; }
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
    ~AvailableList() {
        while (first != 0) {
            ChainNode<T>* next = first->link;
            delete first;
            first = next;
        }
    }
    static AvailableList& GetList() {
        static AvailableList available;
        return available;
    }
    ChainNode<T>* GetNode(const T& value) {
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
class Chain {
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
    void Swap(Chain& b) {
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
    void PushBack(const T& value) {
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
class Polynomial {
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
    Polynomial(const Polynomial& b) : list(b.list) {}
    const Polynomial& operator=(const Polynomial& b) {
        if (this != &b) list = b.list;
        return *this;
    }
    ~Polynomial() {}

    Polynomial operator+(const Polynomial& b) const {
        Polynomial result(*this);
        for (iterator it = b.list.Begin(); it != b.list.End(); ++it)
            result.AddTerm(it->coef, it->exp);
        return result;
    }
    Polynomial operator-(const Polynomial& b) const {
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
    float Evaluate(float x) const {
        float sum = 0;
        for (iterator it = list.Begin(); it != list.End(); ++it)
            sum += (float)(it->coef * pow(x, it->exp));
        return sum;
    }
    friend istream& operator>>(istream& in, Polynomial& p) {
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
    friend ostream& operator<<(ostream& out, const Polynomial& p) {
        int n = 0;
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it) n++;
        out << n;
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it)
            out << ' ' << it->coef << ' ' << it->exp;
        return out;
    }
};

int main() {
    Chain<int> x;
    x.PushBack(10);
    x.PushBack(20);
    Chain<int>::iterator xHere = x.Begin();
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



### ChainNode

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| ChainNode(const T& value = T()) | O(1) | 初始化資料與下一個節點的指標 |

---

### Chain

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| Chain() | O(1) | 建立表頭並指回自己 |
| Chain(const Chain&) | O(n+1) | 逐項複製成獨立串列 |
| operator= | O(n+1) | 複製來源串列，再交換指標與回收舊資料 |
| ~Chain() | O(1) | 整段回收資料節點並刪除表頭 |
| Swap | O(1) | 交換表頭與尾端指標 |
| Clear | O(1) | 將整段資料節點交回回收池 |
| PushBack | O(1) | 取得節點並接到尾端 |
| Begin / End | O(1) | 回傳第一個節點或表頭的迭代器 |

---

### ChainIterator

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| ChainIterator | O(1) | 設定目前節點位置 |
| operator* | O(1) | 取得目前節點的資料 |
| operator-> | O(1) | 取得資料位址 |
| operator++ / operator++(int) | O(1) | 移到下一個節點 |
| operator== / operator!= | O(1) | 比較節點位置 |

---

### AvailableList

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| AvailableList() | O(1) | 初始化空的回收池 |
| GetList | O(1) | 取得同型別共用的回收池 |
| GetNode | O(1) | 取出回收節點，沒有時配置新節點 |
| GetBack | O(1) | 利用首尾指標將整段節點接回回收池 |
| ~AvailableList() | O(a+1) | 程式結束時刪除池中的所有節點 |


---

### Polynomial

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| Polynomial() | O(1) | 建立算式 |
| Polynomial(const Polynomial&) | O(n+1) | 逐項複製來源多項式 |
| operator= | O(n+1) | 複製來源資料，舊節點整段回收 |
| ~Polynomial() | O(1) | 由 Chain 解構子回收節點 |
| AddTerm | O(k+1) | 走訪並建立排序、合併後的串列 |
| operator+ | O(n + m(n+m+1)) | 先複製 A，再逐項加入 B |
| operator- | O(n + m(n+m+1)) | 先複製 A，再加入 B 各項的相反數 |
| operator* | O(n + nm(r+1)) | 配對相乘，每次加入時走訪結果串列 |
| Evaluate | O(n+1) | 逐項計算並加總 |

---

### 輸入輸出

| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| operator>> | O(n+1) | 依遞減順序讀入各項，直接接到尾端 |
| operator<< | O(n+1) | 先計算項數，再輸出係數與指數 |

### 空間複雜度

| 操作 | 空間複雜度 | 說明 |
| --- | --- | --- |
| AddTerm | O(k+1) | 暫存整理後的串列 |
| 加法、減法 | O(n+m+1) | 結果與合併時的暫時串列 |
| 乘法 | O(r+1) | 結果與加入項目時的暫時串列 |
| 複製、指定、輸入 | O(n+1) | 配置來源項數對應的節點 |
| 求值、輸出、迭代器操作 | O(1) | 只使用少量變數 |



## 測試與驗證


### 測試

輸入：

```text
3 3 2 2 1 1 0
2 1 1 -1 0
2
```

主要輸出：

<img width="918" height="431" alt="image" src="https://github.com/user-attachments/assets/b8880671-eb93-4404-9e2f-7041482c1b96" />



### 結論

1. 環狀串列可正確儲存與走訪多項式，表頭作為結束位置。
2. 範例的加、減、乘與求值結果符合手算，抵銷的項也能移除。

## 心得討論

經過這次實作讓我對物件導向有更深入的理解。寫的時候要注意最後一個節點必須指回表頭，走訪時也要在最前面的節點停止，不然可能會一直重複執行。





## 申論及開發報告

### 1. 實作分析

**a. 程式功能**

這份程式使用模板與有表頭的環狀鏈結串列，完成整數係數多項式的加法、減法、乘法、求值和輸入輸出。

- ChainNode：儲存資料與下一個節點的連結。
- Chain、ChainIterator：管理串列並走訪各項資料。
- AvailableList：保存回收的節點，供下次新增時使用。
- Polynomial：合併同類項，並處理多項式運算與複製。

**b. 執行流程**

建立串列時，先配置表頭並讓它指向自己。讀入多項式後，各項依指數遞減接到串列尾端，最後一個節點指回表頭。運算時透過迭代器走訪資料，加入結果時合併相同指數，係數抵銷成零就不保留。

清空或解構串列時，資料節點會整段交給 AvailableList；之後新增資料，先取回收節點，沒有才配置新節點。複製多項式則逐項建立自己的節點，避免兩個物件共用同一條串列。

**c. 維護與擴充分析**

| 項目 | 分析 |
| --- | --- |
| 可讀性 | 節點、串列、迭代器與多項式各自負責不同功能 |
| 可維護性 | 回收操作集中在 AvailableList，方便檢查節點的去向 |
| 擴充性 | 可增加微分，或改進同類項的合併方式 |
| 記憶體管理 | 節點可以重複使用，回收池在程式結束時釋放保留節點 |
| 模板使用 | 串列能存放不同型別，本次多項式以整數係數測試 |

### 2. 優缺點

**優點：** 環狀串列方便依需要增加項目，搭配節點回收也能減少重複配置與釋放。

**缺點：** 指標連結較容易出錯，目前加入同類項時還會重建串列，增加走訪與複製成本。

### 3. 改進方向

可以把加減法改成同時走訪兩個已排序串列，直接把結果接到尾端，減少重複搜尋；加入項目時也可直接調整連結，避免整條串列重新複製。
