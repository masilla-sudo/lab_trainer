#include <fstream>
#include <string>
#include <iostream>

void printCpuDetail(const std::string& field) {
    std::ifstream file("/proc/cpuinfo");
    std::string line;
    while (std::getline(file, line)) {
        if (line.substr(0, field.length()) == field) {
            std::cout << line << std::endl;
            return; // Выводим только первое вхождение
        }
    }
}

int main() {
    printCpuDetail("vendor_id");
    printCpuDetail("model name");
    printCpuDetail("cpu MHz");
    return 0;
}