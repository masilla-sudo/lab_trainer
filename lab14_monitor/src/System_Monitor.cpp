// System_Monitor.cpp — творческое задание блока 2.1
// Системный монитор: периодический опрос параметров системы,
// запись в лог-файл и предупреждения о выходе за диапазон.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#include <thread>
#include <chrono>
#include <iomanip>
#include <sys/statvfs.h>

using namespace std;

// ---------- Пороги предупреждений ----------
const double RAM_WARN_PCT  = 90.0; // занято ОЗУ, %
const double DISK_WARN_GB  = 2.0;  // свободно на диске, ГБ
const double LOAD_WARN     = 1.0;  // средняя загрузка (loadavg 1 мин)
const int    INTERVAL_SEC  = 5;    // период опроса
const int    TOTAL_CYCLES  = 6;    // сколько циклов наблюдения выполнить

// ---------- Чтение файла в строку ----------
string read_file(const string& path) {
    ifstream f(path);
    stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// ---------- Модель процессора (/proc/cpuinfo) ----------
string cpu_model() {
    ifstream f("/proc/cpuinfo");
    string line;
    while (getline(f, line))
        if (line.rfind("model name", 0) == 0) {
            size_t p = line.find(':');
            return line.substr(p + 2);
        }
    return "unknown";
}

// ---------- ОЗУ (/proc/meminfo), в КБ ----------
long mem_field_kb(const string& key) {
    ifstream f("/proc/meminfo");
    string line;
    while (getline(f, line))
        if (line.rfind(key, 0) == 0) {
            size_t p = line.find(':');
            string val = line.substr(p + 1);
            return stol(val); // первая подстрока — число в КБ
        }
    return -1;
}

// ---------- Загрузка (/proc/loadavg) ----------
double load_avg() {
    ifstream f("/proc/loadavg");
    double a, b, c;
    f >> a >> b >> c;
    return a;
}

// ---------- Диск (statvfs) ----------
void disk_info(const string& mount, double& total_gb, double& free_gb) {
    struct statvfs st;
    if (statvfs(mount.c_str(), &st) != 0) {
        total_gb = free_gb = -1;
        return;
    }
    total_gb = (double)st.f_blocks * st.f_frsize / (1024.0 * 1024 * 1024);
    free_gb  = (double)st.f_bavail * st.f_frsize / (1024.0 * 1024 * 1024);
}

// ---------- Строка лога с отметкой времени ----------
void log_line(ofstream& log, const string& msg) {
    time_t now = time(nullptr);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&now));
    cout << '[' << ts << "] " << msg << endl;
    log   << '[' << ts << "] " << msg << '\n';
    log.flush();
}

int main() {
    ofstream log("monitor.log", ios::app);
    if (!log) {
        cerr << "Не удалось открыть лог-файл monitor.log" << endl;
        return 1;
    }

    log_line(log, "=== Системный монитор запущен ===");
    log_line(log, "CPU: " + cpu_model());

    for (int cycle = 1; cycle <= TOTAL_CYCLES; ++cycle) {
        // --- Сбор параметров ---
        long mem_total = mem_field_kb("MemTotal");
        long mem_avail = mem_field_kb("MemAvailable");
        double mem_used_pct = -1;
        if (mem_total > 0 && mem_avail >= 0)
            mem_used_pct = 100.0 * (mem_total - mem_avail) / mem_total;

        double load = load_avg();
        double d_total, d_free;
        disk_info("/", d_total, d_free);

        // --- Строка состояния в лог ---
        ostringstream ss;
        ss << "Цикл " << cycle << ": RAM занято "
           << fixed << setprecision(1) << mem_used_pct << "%, loadavg="
           << setprecision(2) << load << ", диск: свободно "
           << setprecision(2) << d_free << " ГБ из " << d_total << " ГБ";
        log_line(log, ss.str());

        // --- Проверка порогов ---
        if (mem_used_pct > RAM_WARN_PCT) {
            ostringstream w;
            w << "ПРЕДУПРЕЖДЕНИЕ: RAM занято " << fixed << setprecision(1)
              << mem_used_pct << "% (порог " << RAM_WARN_PCT << "%)";
            log_line(log, w.str());
        }
        if (d_free >= 0 && d_free < DISK_WARN_GB) {
            ostringstream w;
            w << "ПРЕДУПРЕЖДЕНИЕ: свободно на диске " << fixed << setprecision(2)
              << d_free << " ГБ (порог " << DISK_WARN_GB << " ГБ)";
            log_line(log, w.str());
        }
        if (load > LOAD_WARN) {
            ostringstream w;
            w << "ПРЕДУПРЕЖДЕНИЕ: loadavg " << fixed << setprecision(2) << load
              << " выше порога " << LOAD_WARN;
            log_line(log, w.str());
        }

        this_thread::sleep_for(chrono::seconds(INTERVAL_SEC));
    }

    log_line(log, "=== Системный монитор завершён ===");
    return 0;
}
