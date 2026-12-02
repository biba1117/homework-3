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
public: // 以下功能可由外部使用
    ChainIterator(ChainNode<T>* p = 0) : current(p) {} // 建立指向 p 的迭代器
    T& operator*() const { return current->data; } // 取得目前節點資料的參考
    T* operator->() const { return &current->data; } // 取得資料位址，方便存取 coef 和 exp
    ChainIterator& operator++() { // 定義前置遞增，先前進再回傳自己
        current = current->link; // 移到下一個節點
        return *this; // 回傳目前物件本身
    } // 結束這個區塊
    ChainIterator operator++(int) { // 定義後置遞增，前進後回傳原本的位置
        ChainIterator old = *this; // 記下前進前的迭代器
        ++(*this); // 呼叫前置遞增往下一個節點
        return old; // 回傳前進前的位置
    } // 結束這個區塊
    bool operator==(const ChainIterator& b) const { return current == b.current; } // 判斷兩個迭代器是否在同一位置
    bool operator!=(const ChainIterator& b) const { return current != b.current; } // 判斷兩個迭代器是否在不同位置
}; // 結束類別或結構的定義

template<class T> // T 代表可替換的資料型別
class AvailableList { // 定義可重複使用節點的回收池
private: // 以下成員供類別內部使用
    ChainNode<T>* first; // 指向回收池的第一個可用節點
public: // 以下功能可由外部使用
    AvailableList() : first(0) {} // 一開始沒有回收節點
    AvailableList(const AvailableList&) = delete; // 禁止複製回收池，避免共用節點
    AvailableList& operator=(const AvailableList&) = delete; // 禁止指定回收池，避免重複釋放
    ~AvailableList() { // 回收池結束使用時釋放保留的節點
        while (first != 0) { // 只要回收池還有節點就繼續
            ChainNode<T>* next = first->link; // 先記下下一個節點，避免刪除後找不到
            delete first; // 真正釋放目前的回收節點
            first = next; // 移到剛才記下的下一個節點
        } // 結束這個區塊
    } // 結束這個區塊
    static AvailableList& GetList() { // 取得這個 T 型別共用的回收池
        static AvailableList available; // 第一次呼叫才建立，之後持續重複使用
        return available; // 回傳回收池的參考
    } // 結束這個區塊
    ChainNode<T>* GetNode(const T& value) { // 取得一個節點並放入指定資料
        if (first == 0) return new ChainNode<T>(value); // 沒有可用節點時才配置新節點
        ChainNode<T>* p = first; // 先取出回收池的第一個節點
        p->data = value; // 將節點改放這次需要的資料
        first = first->link; // 回收池往後移，移除剛取出的節點
        p->link = 0; // 先清除取出節點的舊連結
        return p; // 回傳可使用的節點
    } // 結束這個區塊
    // 把整段節點接到可用串列，之後可再次使用。
    void GetBack(ChainNode<T>* start, ChainNode<T>* last) { // 把一整段節點交回回收池
        last->link = first; // 讓交回的最後一個節點接到原本的回收池
        first = start; // 交回的第一個節點成為回收池開頭
    } // 結束這個區塊
}; // 結束類別或結構的定義
template<class T> // T 代表可替換的資料型別
class Chain { // 定義有表頭的環狀鏈結串列
private: // 以下成員供類別內部使用
    ChainNode<T>* header; // 指向表頭，表頭不存放有效項目
    ChainNode<T>* last; // 指向最後一個資料節點，空串列時指向表頭
public: // 以下功能可由外部使用
    typedef ChainIterator<T> iterator; // 將迭代器型別簡稱為 iterator
    Chain() { // 建立空的環狀串列
        header = new ChainNode<T>; // 配置表頭節點
        header->link = header; // 表頭指回自己，表示串列為空
        last = header; // 空串列的最後位置設為表頭
    } // 結束這個區塊
    Chain(const Chain& b) : Chain() { // 先建立空串列，再複製 b 的各項
        for (iterator it = b.Begin(); it != b.End(); ++it) // 依序走訪 b 的每個資料節點
            PushBack(*it); // 將這一項複製到自己的串列尾端
    } // 結束這個區塊
    Chain& operator=(const Chain& b) { // 定義串列的指定運算子
        if (this != &b) { // 避免把自己指定給自己
            Chain temp(b); // 先建立 b 的獨立複本
            Swap(temp); // 交換串列，舊資料稍後由 temp 回收
        } // 結束這個區塊
        return *this; // 回傳目前物件本身
    } // 結束這個區塊
    ~Chain() { // 串列解構時回收資料節點並刪除表頭
        Clear(); // 把資料節點交回回收池
        delete header; // 釋放這個串列自己的表頭
    } // 結束這個區塊
    void Swap(Chain& b) { // 交換兩個串列的表頭與尾端指標
        ChainNode<T>* p = header; // 暫存原本的表頭
        header = b.header; // 取得 b 的表頭
        b.header = p; // 把原本的表頭交給 b
        p = last; // 暫存原本的尾端
        last = b.last; // 取得 b 的尾端
        b.last = p; // 把原本的尾端交給 b
    } // 結束這個區塊
    void Clear() { // 清空串列，但保留表頭
        if (header->link != header) // 有資料節點時才需要回收
            AvailableList<T>::GetList().GetBack(header->link, last); // 將第一項到最後一項整段交回回收池
        header->link = header; // 表頭指回自己，表示串列為空
        last = header; // 空串列的最後位置設為表頭
    } // 結束這個區塊
    void PushBack(const T& value) { // 在串列尾端加入一筆資料
        ChainNode<T>* p = AvailableList<T>::GetList().GetNode(value); // 優先取用回收池中的節點
        p->link = header; // 新尾端指回表頭，維持環狀結構
        last->link = p; // 原本尾端接到新節點
        last = p; // 更新尾端位置
    } // 結束這個區塊
    iterator Begin() const { return iterator(header->link); } // 回傳第一個資料節點，空串列時是表頭
    iterator End() const { return iterator(header); } // 以表頭表示走訪結束
}; // 結束類別或結構的定義

template<class T> // T 代表可替換的資料型別
struct Term { // 定義多項式的一項
    T coef; // 儲存這一項的係數
    int exp; // 儲存這一項的非負整數指數
    Term(T c = T(), int e = 0) : coef(c), exp(e) {} // 用 c 和 e 初始化係數與指數
}; // 結束類別或結構的定義

template<class T> // T 代表可替換的資料型別
class Polynomial { // 定義多項式模板類別
private: // 以下成員供類別內部使用
    Chain<Term<T> > list; // 用環狀串列儲存多項式各項
    typedef typename Chain<Term<T> >::iterator iterator; // 為多項式的串列迭代器取簡稱

    // 依指數由大到小加入，遇到相同指數就合併。
    void AddTerm(T coef, int exp) { // 加入一項，同時排序並合併相同指數
        if (coef == T()) return; // 係數為零就不必加入
        Chain<Term<T> > result; // 建立整理後的暫時串列
        bool added = false; // 記錄新項是否已經處理
        for (iterator it = list.Begin(); it != list.End(); ++it) { // 依序走訪原本的各項
            if (!added && exp > it->exp) { // 新項指數較大時，要先放在目前項之前
                result.PushBack(Term<T>(coef, exp)); // 將新項加入結果尾端
                added = true; // 記錄新項已經加入或合併
            } // 結束這個區塊
            if (!added && exp == it->exp) { // 新項尚未處理且指數相同時，合併係數
                T sum = it->coef + coef; // 計算兩個相同指數項的係數和
                if (sum != T()) result.PushBack(Term<T>(sum, exp)); // 沒有抵銷成零才保留合併項
                added = true; // 記錄新項已經加入或合併
            } else result.PushBack(*it); // 不需要合併時，保留原本這一項
        } // 結束這個區塊
        if (!added) result.PushBack(Term<T>(coef, exp)); // 新項指數最小時，補在最後面
        list.Swap(result); // 換成整理好的串列，舊節點由 result 回收
    } // 結束這個區塊
public: // 以下功能可由外部使用
    Polynomial() {} // 建立空多項式，list 會自動建構
    Polynomial(const Polynomial& b) : list(b.list) {} // 透過 Chain 的複製建構子逐項複製
    const Polynomial& operator=(const Polynomial& b) { // 定義多項式的指定運算子
        if (this != &b) list = b.list; // 不是自我指定時，複製對方串列
        return *this; // 回傳目前物件本身
    } // 結束這個區塊
    ~Polynomial() {} // list 的解構子會回收資料節點並刪除表頭。

    Polynomial operator+(const Polynomial& b) const { // 計算目前多項式加上 b
        Polynomial result(*this); // 先複製目前多項式，作為運算結果
        for (iterator it = b.list.Begin(); it != b.list.End(); ++it) // 逐項走訪另一個多項式
            result.AddTerm(it->coef, it->exp); // 把對方這一項加進結果
        return result; // 回傳計算完成的多項式
    } // 結束這個區塊
    Polynomial operator-(const Polynomial& b) const { // 計算目前多項式減去 b
        Polynomial result(*this); // 先複製目前多項式，作為運算結果
        for (iterator it = b.list.Begin(); it != b.list.End(); ++it) // 逐項走訪另一個多項式
            result.AddTerm(-it->coef, it->exp); // 把對方係數取負後加進結果
        return result; // 回傳計算完成的多項式
    } // 結束這個區塊
    Polynomial operator*(const Polynomial& b) const { // 計算目前多項式乘以 b
        Polynomial result; // 建立零多項式作為結果
        for (iterator i = list.Begin(); i != list.End(); ++i) // 外層逐項走訪目前多項式
            for (iterator j = b.list.Begin(); j != b.list.End(); ++j) // 內層逐項走訪對方多項式
                result.AddTerm(i->coef * j->coef, i->exp + j->exp); // 係數相乘、指數相加，再合併同類項
        return result; // 回傳計算完成的多項式
    } // 結束這個區塊
    float Evaluate(float x) const { // 計算多項式代入 x 的值
        float sum = 0; // 將累加結果初始化為零
        for (iterator it = list.Begin(); it != list.End(); ++it) // 逐項走訪目前多項式
            sum += (float)(it->coef * pow(x, it->exp)); // 計算係數乘 x 的指數次方，再加到結果
        return sum; // 回傳代入後的總和
    } // 結束這個區塊
    friend istream& operator>>(istream& in, Polynomial& p) { // 定義多項式的輸入運算子
        int n; // 儲存要輸入的項數
        if (!(in >> n)) return in; // 項數讀取失敗就停止
        if (n < 0) { in.setstate(ios::failbit); return in; } // 項數不可為負，錯誤時設定輸入失敗
        Polynomial temp; // 先把輸入放進暫時物件，避免破壞原資料
        int previous = 0; // 記錄上一項指數，第一項不做遞減比較
        for (int i = 0; i < n; i++) { // 讀取指定數量的項目
            T coef; // 儲存這一項的係數
            int exp; // 儲存這一項的非負整數指數
            if (!(in >> coef >> exp)) return in; // 讀取係數和指數，失敗就停止
            if (exp < 0 || coef == T() || (i > 0 && exp >= previous)) { // 檢查非負指數、非零係數與指數嚴格遞減
                in.setstate(ios::failbit); // 將輸入串流標記為失敗
                return in; // 回傳輸入串流，供呼叫端檢查狀態
            } // 結束這個區塊
            temp.list.PushBack(Term<T>(coef, exp)); // 輸入順序已檢查，直接附加到暫時串列
            previous = exp; // 更新上一項的指數
        } // 結束這個區塊
        p.list.Swap(temp.list); // 輸入全部成功後，換成新多項式
        return in; // 回傳輸入串流，供呼叫端檢查狀態
    } // 結束這個區塊
    friend ostream& operator<<(ostream& out, const Polynomial& p) { // 定義多項式的輸出運算子
        int n = 0; // 初始化項數計數器
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it) n++; // 先走訪一次，計算共有幾項
        out << n; // 先輸出題目指定的項數
        for (iterator it = p.list.Begin(); it != p.list.End(); ++it) // 再走訪一次輸出各項
            out << ' ' << it->coef << ' ' << it->exp; // 依序輸出係數和指數
        return out; // 回傳輸出串流，讓輸出可以接續使用
    } // 結束這個區塊
}; // 結束類別或結構的定義



```

### src/main.cpp

```cpp
#include "header.h" // 引入串列與多項式類別

int main() { // 程式從這裡開始執行
    Chain<int> x; // 建立整數串列，示範迭代器
    x.PushBack(10); // 在尾端加入 10
    x.PushBack(20); // 在尾端加入 20
    Chain<int>::iterator xHere = x.Begin(); // 取得第一個節點的位置
    Chain<int>::iterator xEnd = x.End(); // 取得代表結束的表頭位置
    cout << "Chain: "; // 輸出串列示範的標題
    for (; xHere != xEnd; ++xHere) cout << *xHere << ' '; // 從頭走到表頭前，逐一輸出資料
    cout << endl; // 輸出換行

    Polynomial<int> A, B; // 建立整數係數的兩個多項式
    cout << "輸入 A（項數，接著依指數遞減輸入係數 指數）：\n"; // 顯示提示或輸出這項結果
    if (!(cin >> A)) { cout << "輸入錯誤\n"; return 1; } // 讀取 A，格式錯誤就顯示訊息並結束
    cout << "輸入 B：\n"; // 顯示提示或輸出這項結果
    if (!(cin >> B)) { cout << "輸入錯誤\n"; return 1; } // 讀取 B，格式錯誤就顯示訊息並結束
    cout << "A = " << A << endl; // 顯示提示或輸出這項結果
    cout << "B = " << B << endl; // 顯示提示或輸出這項結果
    cout << "A + B = " << A + B << endl; // 顯示提示或輸出這項結果
    cout << "A - B = " << A - B << endl; // 顯示提示或輸出這項結果
    cout << "A * B = " << A * B << endl; // 顯示提示或輸出這項結果

    Polynomial<int> C(A); // 使用複製建構子複製 A
    Polynomial<int> D; // 建立空多項式 D
    D = B; // 使用指定運算子複製 B
    cout << "複製 A = " << C << endl; // 顯示提示或輸出這項結果
    cout << "指定 B = " << D << endl; // 顯示提示或輸出這項結果
    float value; // 儲存要代入的 x 值
    cout << "輸入 x：\n"; // 顯示提示或輸出這項結果
    if (!(cin >> value)) return 1; // 讀取 x，失敗就結束程式
    cout << "A(" << value << ") = " << A.Evaluate(value) << endl; // 顯示提示或輸出這項結果
    cout << "B(" << value << ") = " << B.Evaluate(value) << endl; // 顯示提示或輸出這項結果
    return 0; // 正常結束程式
} // 結束這個區塊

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

AddTerm 會建立整理後的串列，因此每次加入可能走訪並複製原有的 k 項。乘法除了兩層配對迴圈，還有合併的成本，不能直接當成 O(nm)。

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
3. 已加入 AvailableList，清空串列後的節點可重複使用。

## 心得討論

這次做的鏈結串列跟之前的動態陣列不同，每筆資料都是一個獨立節點，而且最後一個節點要接回表頭，所以在跑資料的時候要特別注意，不然很容易變成無限迴圈。

複製物件時如果只複製指標，兩個物件就會用到同一組節點，這樣改一邊另一邊也會被改到。所以我是把資料一個一個複製過去，讓兩個物件各自擁有自己的節點。物件刪除時，再把節點放回 AvailableList。

合併串列的部分目前是先建立新串列來做，雖然會多花一些複製資料的時間，但程式比較好寫也比較容易除錯。之後如果想再優化，可以直接改節點連線，效率應該會更好。

