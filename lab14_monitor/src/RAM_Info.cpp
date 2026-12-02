#include <iostream>
#include <sys/sysinfo.h>

int main() {
    struct sysinfo si;

    if (sysinfo(&si) == 0) {
        // Умножаем количество блоков на размер одного блока (unit)
        long long total_ram = (long long)si.totalram * si.mem_unit;
        long long free_ram = (long long)si.freeram * si.mem_unit;

        std::cout << "Общая память: " << total_ram / (1024 * 1024) << " MB" << std::endl;
        std::cout << "Свободная память: " << free_ram / (1024 * 1024) << " MB" << std::endl;
    } else {
        std::cerr << "Ошибка при получении данных sysinfo" << std::endl;
        return 1;
    }

    return 0;
}