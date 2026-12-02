#include <sys/statvfs.h>
#include <iostream>

int main() {
    struct statvfs ds;

    // Путь к разделу (например, "/" или "/home")
    if (statvfs("/", &ds) == 0) {
        unsigned long long block_size = ds.f_frsize; // Размер одного фрагмента/блока
        unsigned long long total = ds.f_blocks * block_size;
        unsigned long long free = ds.f_bfree * block_size;
        unsigned long long available = ds.f_bavail * block_size; // Доступно обычному пользователю

        std::cout << "Всего на диске: " << total / (1024 * 1024 * 1024) << " GB" << std::endl;
        std::cout << "Свободно: " << free / (1024 * 1024 * 1024) << " GB" << std::endl;
        std::cout << "Доступно (без root): " << available / (1024 * 1024 * 1024) << " GB" << std::endl;
    }
    return 0;
}