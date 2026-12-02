#include <iostream>
#include <cpuid.h>
#include <string>
#include <vector>

void get_cpuid(unsigned int leaf, unsigned int *eax, unsigned int *ebx, unsigned int *ecx, unsigned int *edx) {
    __get_cpuid(leaf, eax, ebx, ecx, edx);
}

int main() {
    unsigned int eax, ebx, ecx, edx;

    // --- 1. Получение Vendor ID (Производитель) ---
    // Используем leaf 0
    get_cpuid(0, &eax, &ebx, &ecx, &edx);
    
    char vendor[13];
    // Порядок регистров для Vendor ID: EBX, EDX, ECX
    *((unsigned int*)(vendor)) = ebx;
    *((unsigned int*)(vendor + 4)) = edx;
    *((unsigned int*)(vendor + 8)) = ecx;
    vendor[12] = '\0';
    std::cout << "Vendor: " << vendor << std::endl;

    // --- 2. Получение Brand String (Полное название модели) ---
    // Для этого используются функции 0x80000002, 0x80000003, 0x80000004
    char brand[49];
    for (unsigned int i = 0; i < 3; i++) {
        get_cpuid(0x80000002 + i, &eax, &ebx, &ecx, &edx);
        *((unsigned int*)(brand + i * 16)) = eax;
        *((unsigned int*)(brand + i * 16 + 4)) = ebx;
        *((unsigned int*)(brand + i * 16 + 8)) = ecx;
        *((unsigned int*)(brand + i * 16 + 12)) = edx;
    }
    brand[48] = '\0';
    std::cout << "Model: " << brand << std::endl;

    // --- 3. Проверка поддержки инструкций (например, SSE3) ---
    get_cpuid(1, &eax, &ebx, &ecx, &edx);
    bool sse3 = (ecx & (1 << 0));
    std::cout << "SSE3 support: " << (sse3 ? "Yes" : "No") << std::endl;

    return 0;
}