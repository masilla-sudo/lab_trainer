#include <unistd.h>
#include <iostream>

int main() {
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    
    long long total_ram = (long long)pages * page_size;
    
    std::cout << "Общая память: " << total_ram / (1024 * 1024) << " MB" << std::endl;
    return 0;
}