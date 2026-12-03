// Serial_CRC_Frame.cpp - интеграция CRC-16 с каналом RS-232C (ЛР2).
// Кадр: STX | payload | CRC-16 (старший, младший байт) | ETX.
// Физический COM-порт в devcontainer недоступен - канал эмулируется парой pty
// с настройками termios 9600 8N1, как в ЛР2 (блок 2.2).
#include <iostream>
#include <string>
#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
using namespace std;
// CRC-16: полином 0x8005, начальное значение 0xFFFF (MSB-first)
uint16_t crc16(const string& b) {
    uint16_t crc = 0xFFFF;
    for (unsigned char c : b) {
        crc ^= uint16_t(c) << 8;
        for (int i = 0; i < 8; ++i)
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x8005) : uint16_t(crc << 1);
    }
    return crc;
}
string frame(const string& payload, const string& crc_src) {
    uint16_t c = crc16(crc_src);
    string f;
    f += char(0x02);            // STX
    f += payload;
    f += char((c >> 8) & 0xFF); // CRC старший
    f += char(c & 0xFF);        // CRC младший
    f += char(0x03);            // ETX
    return f;
}
string hexdump(const string& s) {
    char buf[4]; string out;
    for (unsigned char c : s) { snprintf(buf, sizeof(buf), "%02X ", c); out += buf; }
    return out;
}
int main() {
    cout << "=== Передача кадров с CRC-16 через RS-232C (эмуляция парой pty, 9600 8N1) ===\n";
    int m = posix_openpt(O_RDWR | O_NOCTTY);
    if (m < 0) { perror("posix_openpt"); return 1; }
    grantpt(m); unlockpt(m);
    int s = open(ptsname(m), O_RDWR | O_NOCTTY); // "приёмник" на другом конце канала
    termios t{};
    tcgetattr(s, &t);
    cfmakeraw(&t);
    cfsetispeed(&t, B9600); cfsetospeed(&t, B9600);
    t.c_cflag |= CS8 | CLOCAL | CREAD;
    t.c_cc[VMIN] = 0; t.c_cc[VTIME] = 5;
    tcsetattr(s, TCSANOW, &t);
    auto rx = [&](string& out) -> bool {
        out.clear(); char ch;
        for (int guard = 0; guard < 300; ++guard) {
            ssize_t n = read(s, &ch, 1);
            if (n == 1) { out += ch; if ((unsigned char)ch == 0x03) return true; }
            else if (n == 0) usleep(10000);
            else return false;
        }
        return false;
    };
    auto process = [&](const string& label, const string& payload_orig, bool corrupt) {
        string sent = frame(payload_orig, payload_orig);
        if (corrupt) {                    // имитация помехи в канале:
            string p = payload_orig;      // бит payload искажён, CRC осталась от исходного
            p[0] = char(p[0] ^ 0x01);     // 'C'(0x43) -> 'B'(0x42)
            sent = frame(p, payload_orig);
        }
        write(m, sent.data(), sent.size());
        tcdrain(m);
        string got;
        cout << label << "\n";
        if (!rx(got)) { cout << "  Тайм-аут приёма\n\n"; return; }
        cout << "  Передан:  " << hexdump(sent) << "\n";
        cout << "  Принят:   " << hexdump(got) << "\n";
        if (got.size() < 4 || (unsigned char)got[0] != 0x02 || (unsigned char)got.back() != 0x03) {
            cout << "  ВЕРДИКТ: кадр повреждён (нет STX/ETX) — ОТБРОШЕН\n\n"; return;
        }
        string payload = got.substr(1, got.size() - 4); // байты между STX и полем CRC
        uint16_t rc = uint16_t((unsigned char)got[got.size()-3] << 8 | (unsigned char)got[got.size()-2]);
        uint16_t calc = crc16(payload);
        cout << "  Payload: '" << payload << "'\n";
        cout << "  CRC в кадре: 0x" << hex << uppercase << rc
             << ", вычисленная по payload: 0x" << calc << dec << nouppercase << "\n";
        if (rc == calc)
            cout << "  ВЕРДИКТ: кадр ПРИНЯТ, данные достоверны\n\n";
        else
            cout << "  ВЕРДИКТ: ОШИБКА CRC — кадр ОТБРОШЕН, запрошена повторная передача\n\n";
    };
    process("Кадр 1 (канал без ошибок)",       "CMD:RAM? SEQ:0001", false);
    process("Кадр 2 (искажён бит в payload)", "CMD:CPU? SEQ:0002", true);
    close(s); close(m);
    return 0;
}
