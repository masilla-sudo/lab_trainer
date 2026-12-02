#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

struct CacheInfo {
    std::string level;
    std::string type;
    std::string size;
};

class CpuCacheParser {
public:
    static std::vector<CacheInfo> getCacheDetails() {
        std::vector<CacheInfo> caches;
        std::string base_path = "/sys/devices/system/cpu/cpu0/cache/";

        if (!fs::exists(base_path)) return caches;

        // Перебираем папки index0, index1, index2...
        for (const auto& entry : fs::directory_iterator(base_path)) {
            if (entry.is_directory()) {
                CacheInfo info;
                info.level = readFile(entry.path() / "level");
                info.type  = readFile(entry.path() / "type");
                info.size  = readFile(entry.path() / "size");
                caches.push_back(info);
            }
        }
        return caches;
    }

private:
    static std::string readFile(const fs::path& path) {
        std::ifstream file(path);
        std::string content;
        if (file >> content) return content;
        return "unknown";
    }
};

int main() {
    auto caches = CpuCacheParser::getCacheDetails();

    std::cout << "--- Информация о кэш-памяти ---" << std::endl;
    for (const auto& cache : caches) {
        std::cout << "Уровень: L" << cache.level 
                  << " | Тип: " << cache.type 
                  << " | Размер: " << cache.size << std::endl;
    }

    return 0;
}