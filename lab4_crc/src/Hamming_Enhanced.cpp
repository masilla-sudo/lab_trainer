// Hamming_Enhanced.cpp - произведение кодов: Хэмминг (15,11) + бит чётности P.
// Классификация ошибок по четырём сочетаниям {синдром, чётность} (методичка, блок 2.5).
#include <iostream>
#include <string>
#include <vector>
using namespace std;
int syndromeOf(const int a[15]) {
    int s0 = a[0]^a[4]^a[5]^a[7]^a[8]^a[10]^a[12]^a[14];
    int s1 = a[1]^a[4]^a[6]^a[7]^a[9]^a[10]^a[13]^a[14];
    int s2 = a[2]^a[5]^a[6]^a[7]^a[11]^a[12]^a[13]^a[14];
    int s3 = a[3]^a[8]^a[9]^a[10]^a[11]^a[12]^a[13]^a[14];
    return s3*8 + s2*4 + s1*2 + s0;
}
string sbits(int S) { string s; for (int i = 3; i >= 0; --i) s += char('0'+((S>>i)&1)); return s; }
int main() {
    const string base = "101000110111010"; // кодовое слово из методички
    vector<int> pos_of(16, -1);
    for (int p = 0; p < 15; ++p) {
        int e[15] = {}; e[p] = 1;
        pos_of[syndromeOf(e)] = p;
    }
    cout << "=== Код Хэмминга (15,11) + бит чётности P (произведение кодов) ===\n";
    cout << "Исходное слово: " << base << " (a14..a0); P = чётность всех 15 бит\n\n";
    struct Scen { string name; vector<int> pos; bool flipP; };
    vector<Scen> sc = {
        {"1. Канал без ошибок",               {},          false},
        {"2. Одиночная ошибка a10",           {10},        false},
        {"3. Двукратная a10+a11",             {10,11},     false},
        {"4. Трёхкратная a7+a10+a11",         {7,10,11},   false},
        {"5. Четырёхкратная a11..a14",        {11,12,13,14}, false},
        {"6. Одиночная в бите чётности P",    {},          true},
    };
    for (const auto& s : sc) {
        int a[15]; for (int i = 0; i < 15; ++i) a[14-i] = base[i]-'0';
        int P = 0; for (int i = 0; i < 15; ++i) P ^= a[i];
        int Precv = P;
        for (int p : s.pos) a[p] ^= 1;   // помеха вводится ПОСЛЕ кодирования
        if (s.flipP) Precv ^= 1;
        int S = syndromeOf(a);
        int total = Precv; for (int i = 0; i < 15; ++i) total ^= a[i];
        cout << s.name << "\n";
        cout << "  Принято (16 бит): ";
        for (int i = 14; i >= 0; --i) cout << a[i];
        cout << Precv << "\n";
        cout << "  Синдром S: " << sbits(S) << ", сумма по чётности: " << total << "\n";
        if (S == 0 && total == 0)
            cout << "  Вердикт: ошибок нет ИЛИ не обнаружима ошибка кратности >= 4\n\n";
        else if (S != 0 && total == 1) {
            int p = pos_of[S];
            cout << "  Вердикт: одиночная ошибка в a" << p
                 << " — исправляется автоматически, сообщение верхнему уровню не выдаётся\n";
            a[p] ^= 1;
            cout << "  Исправленное слово: ";
            for (int i = 14; i >= 0; --i) cout << a[i];
            cout << "\n\n";
        }
        else if (S != 0 && total == 0)
            cout << "  Вердикт: двукратная (чётной кратности) ошибка — НЕ исправляется,"
                    " сообщение вышестоящему протоколу; слово передаётся без изменений\n\n";
        else
            cout << "  Вердикт: нулевой синдром при ненулевой чётности — ошибка нечётной"
                    " кратности (>=3); исправление НЕ выполняется, сообщение верхнему протоколу\n\n";
    }
    return 0;
}
