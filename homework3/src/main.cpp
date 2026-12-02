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
