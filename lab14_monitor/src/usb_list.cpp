
#include <libudev.h>
#include <iostream>
#include <iomanip>

int main() {
    // 1. Инициализация контекста udev
    struct udev* udev = udev_new();
    if (!udev) {
        std::cerr << "Не удалось инициализировать udev" << std::endl;
        return 1;
    }

    // 2. Создание объекта перечисления (enumerate)
    struct udev_enumerate* enumerate = udev_enumerate_new(udev);
    
    // Фильтруем устройства: ищем только те, что относятся к подсистеме "usb"
    // Для видеокарт можно использовать "pci" или "drm"
    udev_enumerate_add_match_subsystem(enumerate, "usb");
    udev_enumerate_scan_devices(enumerate);

    struct udev_list_entry* devices = udev_enumerate_get_list_entry(enumerate);
    struct udev_list_entry* entry;

    std::cout << std::left << std::setw(20) << "ID устройства" << " | " << "Производитель/Модель" << std::endl;
    std::cout << std::string(60, '-') << std::endl;

    // 3. Перебор найденных устройств
    udev_list_entry_foreach(entry, devices) {
        const char* path = udev_list_entry_get_name(entry);
        struct udev_device* dev = udev_device_new_from_syspath(udev, path);

        // Нам нужны только "родительские" USB-устройства (фильтруем интерфейсы и эндпоинты)
        if (udev_device_get_devtype(dev) && std::string(udev_device_get_devtype(dev)) == "usb_device") {
            
            const char* vendor = udev_device_get_sysattr_value(dev, "manufacturer");
            const char* product = udev_device_get_sysattr_value(dev, "product");
            const char* serial = udev_device_get_sysattr_value(dev, "serial");

            std::cout << std::setw(20) << (serial ? serial : "N/A") << " | "
                      << (vendor ? vendor : "Unknown") << " " 
                      << (product ? product : "") << std::endl;
        }

        udev_device_unref(dev);
    }

    // 4. Очистка ресурсов
    udev_enumerate_unref(enumerate);
    udev_unref(udev);

    return 0;
}