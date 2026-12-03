// Hamming_Decode.cpp - декодер Хэмминга (15,11): синдром по формулам (1)-(4),
// таблица «синдром -> позиция» и коррекция одиночной ошибки
#include <iostream>
#include <string>
#include <vector>
using namespace std;
int syndromeOf(const int a[15]) {
    int s0 = a[0]^a[4]^a[5]^a[7]^a[8]^a[10]^a[12]^a[14];   // (1)
    int s1 = a[1]^a[4]^a[6]^a[7]^a[9]^a[10]^a[13]^a[14];   // (2)
    int s2 = a[2]^a[5]^a[6]^a[7]^a[11]^a[12]^a[13]^a[14];  // (3)
    int s3 = a[3]^a[8]^a[9]^a[10]^a[11]^a[12]^a[13]^a[14]; // (4)
    return s3*8 + s2*4 + s1*2 + s0;
}
string sbits(int S) { string s; for (int i = 3; i >= 0; --i) s += char('0'+((S>>i)&1)); return s; }
string wstr(const int a[15]) { string w; for (int i = 14; i >= 0; --i) w += char('0'+a[i]); return w; }
int main() {
    const string ref = "101000110111010"; // эталон из методички
    // Таблица «синдром -> позиция» строится по векторам одиночных ошибок
    vector<int> pos_of(16, -1);
    for (int p = 0; p < 15; ++p) {
        int e[15] = {}; e[p] = 1;
        pos_of[syndromeOf(e)] = p;
    }
    cout << "=== Декодирование Хэмминга (15,11): формулы (1)-(4) и коррекция ===\n";
    cout << "Эталонное слово: " << ref << "\n\n";
    cout << "Таблица «синдром -> позиция» (синдром НЕ равен номеру разряда):\n";
    for (int S = 1; S < 16; ++S)
        cout << "  S=" << sbits(S) << " -> a" << pos_of[S] << "\n";
    cout << "\n";
    struct Scen { string name; vector<int> pos; };
    vector<Scen> sc = {
        {"Сценарий 1. Канал без ошибок",          {}},
        {"Сценарий 2. Одиночная ошибка в a10",    {10}},
        {"Сценарий 3. Двукратная a10+a11",        {10,11}},
    };
    for (const auto& s : sc) {
        int a[15]; for (int i = 0; i < 15; ++i) a[14-i] = ref[i]-'0';
        for (int p : s.pos) a[p] ^= 1;
        cout << s.name << "\n";
        cout << "  Принято:   " << wstr(a) << "\n";
        int S = syndromeOf(a);
        cout << "  Синдром S: " << sbits(S);
        if (S == 0) {
            cout << "  -> ошибок нет, слово принято без изменений\n\n";
            continue;
        }
        int p = pos_of[S];
        cout << "  -> опознаватель указывает на a" << p << " — инвертируем\n";
        a[p] ^= 1;
        cout << "  Коррекция: " << wstr(a) << " (синдром после коррекции: "
             << sbits(syndromeOf(a)) << ")\n";
        if (s.pos.size() > 1)
            cout << "  ВНИМАНИЕ: реально ошибок было 2 — декодер выполнил ЛОЖНУЮ коррекцию a"
                 << p << " (код с d=3 исправляет только одиночные ошибки)\n\n";
        else
            cout << "  Сравнение с эталоном: "
                 << (wstr(a) == ref ? "совпадает — ошибка исправлена верно" : "РАСХОЖДЕНИЕ") << "\n\n";
    }
    return 0;
}
