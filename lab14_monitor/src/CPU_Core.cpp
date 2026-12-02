#include <unistd.h>
#include <iostream>

int main() {
    // Количество ядер, доступных системе в данный момент
    long nprocs = sysconf(_SC_NPROCESSORS_ONLN);
    // Общее количество ядер, сконфигурированных в системе
    long nprocs_conf = sysconf(_SC_NPROCESSORS_CONF);
    
    std::cout << "Логических ядер (online): " << nprocs << std::endl;
    return 0;
}