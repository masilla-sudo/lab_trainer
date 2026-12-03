// CRC_Calc.cpp - вычисление CRC побитовой модуль-2 арифметикой
// (методические указания, блок 2.5: деление полиномов по модулю 2)
#include <iostream>
#include <string>
#include <utility>
using namespace std;
// XOR двух битовых строк одинаковой длины
string xor_bits(const string& a, const string& b) {
    string r; r.reserve(a.size());
    for (size_t i = 0; i < a.size(); ++i) r += (a[i] == b[i] ? '0' : '1');
    return r;
}
// Деление по модулю 2: возвращает {частное, остаток}
pair<string,string> crc_divide(const string& dividend, const string& G) {
    string rem = dividend.substr(0, G.size());
    string quot;
    for (size_t i = G.size(); i <= dividend.size(); ++i) {
        quot += (rem[0] == '1' ? '1' : '0');
        if (rem[0] == '1') rem = xor_bits(rem, G).substr(1);
        else               rem = rem.substr(1);
        if (i < dividend.size()) rem += dividend[i];
    }
    return {quot, rem}; // rem имеет длину G.size()-1
}
int main() {
    const string M = "1101011011", G = "10011"; // контрольный пример методички
    cout << "=== Вычисление CRC (побитовая модуль-2 арифметика) ===\n";
    cout << "Сообщение:           " << M << "\n";
    cout << "Полином-генератор G: " << G << " (степень " << G.size()-1 << ")\n";
    string div = M + string(G.size()-1, '0');
    cout << "Делимое (M + " << G.size()-1 << " нулей): " << div << "\n\n";
    auto [quot, rem] = crc_divide(div, G);
    cout << "Частное (отбрасывается): " << quot << "\n";
    cout << "Остаток (CRC-код):       " << rem << "\n";
    string word = M + rem;
    cout << "Передаваемое слово:      " << word << "\n\n";
    // Проверка приёмником (вариант 2): остаток от деления всего слова на G
    auto [q2, r2] = crc_divide(word, G);
    cout << "Проверка приёмником: остаток от деления принятого слова на G = "
         << r2 << (r2.find('1') == string::npos ?
                   "  -> ошибок нет, сообщение принято" : "  -> ОШИБКА!") << "\n";
    return 0;
}
