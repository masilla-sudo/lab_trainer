#include <unistd.h>
#include <iostream>

int main() {
    long l1_size = sysconf(_SC_LEVEL1_DCACHE_SIZE);
    long l2_size = sysconf(_SC_LEVEL2_CACHE_SIZE);
    long l3_size = sysconf(_SC_LEVEL3_CACHE_SIZE);

    std::cout << "L1 D-Cache: " << l1_size / 1024 << " KB" << std::endl;
    std::cout << "L2 Cache: " << l2_size / 1024 << " KB" << std::endl;
    std::cout << "L3 Cache: " << l3_size / 1024 << " KB" << std::endl;

    return 0;
}