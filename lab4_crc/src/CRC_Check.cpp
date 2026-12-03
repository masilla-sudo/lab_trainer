// CRC_Check.cpp - проверка CRC на стороне приёмника, четыре сценария канала
#include <iostream>
#include <string>
#include <utility>
#include <vector>
using namespace std;
string xor_bits(const string& a, const string& b) {
    string r; r.reserve(a.size());
    for (size_t i = 0; i < a.size(); ++i) r += (a[i] == b[i] ? '0' : '1');
    return r;
}
pair<string,string> crc_divide(const string& dividend, const string& G) {
    string rem = dividend.substr(0, G.size());
    string quot;
    for (size_t i = G.size(); i <= dividend.size(); ++i) {
        quot += (rem[0] == '1' ? '1' : '0');
        if (rem[0] == '1') rem = xor_bits(rem, G).substr(1);
        else               rem = rem.substr(1);
        if (i < dividend.size()) rem += dividend[i];
    }
    return {quot, rem};
}
int main() {
    const string word = "11010110111110", G = "10011"; // слово из примера методички
    cout << "=== Проверка CRC приёмником (остаток всего слова) ===\n";
    cout << "Эталонное слово: " << word << ", G = " << G << "\n\n";
    vector<pair<string,string>> scenarios = {
        {"A. Канал без ошибок (e = 0)",           string(word.size(), '0')},
        {"B. Одиночная ошибка (x^10)",            "00010000000000"},
        {"C. Двукратная ошибка (x^13 и x^7)",     "10000010000000"},
        {"D. Пакетная, кратная G: e = G*x^9",     "10011000000000"},
    };
    for (const auto& [name, e] : scenarios) {
        string received(word.size(), '0');
        for (size_t i = 0; i < word.size(); ++i)
            received[i] = (word[i] == e[i] ? '0' : '1');
        auto [q, r] = crc_divide(received, G);
        bool ok = (r.find('1') == string::npos);
        cout << name << "\n";
        cout << "  Принято:  " << received << "\n";
        cout << "  Остаток:  " << r
             << (ok ? "  -> ПРИНЯТО" : "  -> ОБНАРУЖЕНА ОШИБКА, запрос повтора") << "\n\n";
    }
    return 0;
}
