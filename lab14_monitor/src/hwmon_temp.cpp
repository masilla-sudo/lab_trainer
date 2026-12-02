#include <libudev.h>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    struct udev* udev = udev_new();
    if (!udev) return 1;

    struct udev_enumerate* enumerate = udev_enumerate_new(udev);
    udev_enumerate_add_match_subsystem(enumerate, "hwmon");
    udev_enumerate_scan_devices(enumerate);

    struct udev_list_entry* devices = udev_enumerate_get_list_entry(enumerate);
    struct udev_list_entry* entry;

    udev_list_entry_foreach(entry, devices) {
        // --- отсюда начинается фрагмент методички ---
        const char *path = udev_list_entry_get_name(entry);
        struct udev_device* dev = udev_device_new_from_syspath(udev, path);

        const char* hwmon_name = udev_device_get_sysattr_value(dev, "name");

        std::string temp_path = std::string(udev_device_get_syspath(dev)) + "/temp1_input";
        std::ifstream temp_file(temp_path);
        std::string milli_degree;

        if (temp_file >> milli_degree) {
            float celsius = std::stoi(milli_degree) / 1000.0;
            std::cout << "Датчик: " << (hwmon_name ? hwmon_name : "unknown")
                      << " | Температура: " << celsius << "°C" << std::endl;
        }
        udev_device_unref(dev);
    }

    udev_enumerate_unref(enumerate);
    udev_unref(udev);
    return 0;
}
