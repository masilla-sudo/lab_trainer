#include <sys/sysinfo.h>
#include <iostream>
#include <iomanip>

int main() {
    struct sysinfo si;
    if (sysinfo(&si) == 0) {
        // Значения хранятся в массиве loads (1, 5, 15 мин)
        // Их нужно разделить на 65536.0 (константа 1 << SI_LOAD_SHIFT)
        double load_1min = si.loads[0] / 65536.0;
        
        std::cout << "Средняя загрузка (1 мин): " << std::fixed << std::setprecision(2) 
                  << load_1min << std::endl;
        
        // Load > количества ядер означает перегрузку системы
    }
    return 0;
}
