#include <libudev.h>
#include <iostream>
#include <vector>

int main() {
    // 1. Инициализация udev
    struct udev* udev = udev_new();
    
    // 2. Создание монитора
    // "udev" — это источник событий из пространства пользователя
    struct udev_monitor* mon = udev_monitor_new_from_netlink(udev, "udev");

    // 3. Установка фильтра (необязательно, но полезно для производительности)
    // Отслеживаем только блочные устройства (флешки, диски)
    udev_monitor_filter_add_match_subsystem_devtype(mon, "block", "partition");
    
    // 4. Запуск мониторинга
    udev_monitor_enable_receiving(mon);

    // Получаем файловый дескриптор для использования с select/poll (если нужно)
    int fd = udev_monitor_get_fd(mon);

    std::cout << "Ожидание подключения устройств... (Нажмите Ctrl+C для выхода)" << std::endl;

    while (true) {
        // 5. Получение устройства (блокирующий вызов в данном простом примере)
        struct udev_device* dev = udev_monitor_receive_device(mon);
        
        if (dev) {
            const char* action = udev_device_get_action(dev); // add, remove, change
            const char* devnode = udev_device_get_devnode(dev); // /dev/sdb1
            
            if (std::string(action) == "add") {
                std::cout << "[СОБЫТИЕ] Устройство подключено: " << devnode << std::endl;
                // Здесь можно вызвать вашу функцию: например, mount или запуск скрипта
            } 
            else if (std::string(action) == "remove") {
                std::cout << "[СОБЫТИЕ] Устройство извлечено: " << devnode << std::endl;
            }

            udev_device_unref(dev);
        }
    }

    udev_monitor_unref(mon);
    udev_unref(udev);
    return 0;
}