#include <iostream>
#include <vector>
#include <libusb-1.0/libusb.h>

// Константы классов USB
const uint8_t USB_CLASS_HID = 0x03;
const uint8_t USB_CLASS_MASS_STORAGE = 0x08;

bool is_target_class(libusb_device *dev, uint8_t target_class) {
    libusb_device_descriptor desc;
    if (libusb_get_device_descriptor(dev, &desc) < 0) return false;

    // 1. Проверка на уровне устройства
    if (desc.bDeviceClass == target_class) return true;

    // 2. Если класс 0, проверяем интерфейсы в конфигурации
    if (desc.bDeviceClass == 0) {
        libusb_config_descriptor *config;
        if (libusb_get_config_descriptor(dev, 0, &config) == 0) {
            for (uint8_t i = 0; i < config->bNumInterfaces; i++) {
                const libusb_interface_descriptor *inter = config->interface[i].altsetting;
                if (inter->bInterfaceClass == target_class) {
                    libusb_free_config_descriptor(config);
                    return true;
                }
            }
            libusb_free_config_descriptor(config);
        }
    }
    return false;
}

void print_usb_text(libusb_device_handle *handle, uint8_t index, const char* label) {
    if (index == 0) return;
    unsigned char data[256];
    if (libusb_get_string_descriptor_ascii(handle, index, data, sizeof(data)) > 0) {
        std::cout << "  " << label << ": " << data << std::endl;
    }
}

int main() {
    libusb_context *ctx = nullptr;
    libusb_init(&ctx);

    libusb_device **devs;
    ssize_t cnt = libusb_get_device_list(ctx, &devs);

    for (ssize_t i = 0; i < cnt; i++) {
        bool is_hid = is_target_class(devs[i], USB_CLASS_HID);
        bool is_disk = is_target_class(devs[i], USB_CLASS_MASS_STORAGE);

        if (is_hid || is_disk) {
            libusb_device_descriptor desc;
            libusb_get_device_descriptor(devs[i], &desc);
            
            std::cout << "[" << (is_hid ? "HID Устройство" : "Накопитель") << "] "
                      << std::hex << desc.idVendor << ":" << desc.idProduct << std::dec << std::endl;

            libusb_device_handle *handle = nullptr;
            if (libusb_open(devs[i], &handle) == 0) {
                print_usb_text(handle, desc.iManufacturer, "Производитель");
                print_usb_text(handle, desc.iProduct, "Модель");
                libusb_close(handle);
            } else {
                std::cout << "  (Нет прав доступа к текстовым дескрипторам)" << std::endl;
            }
        }
    }

    libusb_free_device_list(devs, 1);
    libusb_exit(ctx);
    return 0;
}
