#include <iostream>
#include <vector>
#include <iomanip>
#include <libusb-1.0/libusb.h>

void print_device_info(libusb_device *dev) {
    libusb_device_descriptor desc;
    int r = libusb_get_device_descriptor(dev, &desc);
    if (r < 0) return;

    libusb_device_handle *handle = nullptr;
    r = libusb_open(dev, &handle);
    
    // Если устройство защищено системой (например, USB-клавиатура),
    // открыть его без sudo может не получиться.
    if (r < 0) {
        std::cout << "ID " << std::hex << std::setw(4) << std::setfill('0') << desc.idVendor 
                  << ":" << desc.idProduct << " [Доступ ограничен]" << std::dec << std::endl;
        return;
    }

    unsigned char manufacturer[256], product[256], serial[256];

    // Извлекаем строки по их индексам из дескриптора
    if (desc.iManufacturer > 0)
        libusb_get_string_descriptor_ascii(handle, desc.iManufacturer, manufacturer, sizeof(manufacturer));
    else
        sprintf((char*)manufacturer, "N/A");

    if (desc.iProduct > 0)
        libusb_get_string_descriptor_ascii(handle, desc.iProduct, product, sizeof(product));
    else
        sprintf((char*)product, "N/A");

    if (desc.iSerialNumber > 0)
        libusb_get_string_descriptor_ascii(handle, desc.iSerialNumber, serial, sizeof(serial));
    else
        sprintf((char*)serial, "N/A");

    std::cout << "ID " << std::hex << std::setw(4) << std::setfill('0') << desc.idVendor 
              << ":" << desc.idProduct << std::dec
              << " | Mfr: " << manufacturer 
              << " | Prod: " << product 
              << " | SN: " << serial << std::endl;

    libusb_close(handle);
}

int main() {
    libusb_context *ctx = nullptr;
    if (libusb_init(&ctx) < 0) return 1;

    libusb_device **devs;
    ssize_t cnt = libusb_get_device_list(ctx, &devs);
    
    if (cnt < 0) {
        libusb_exit(ctx);
        return 1;
    }

    std::cout << "Найдено USB устройств: " << cnt << "\n" << std::endl;

    for (ssize_t i = 0; i < cnt; i++) {
        print_device_info(devs[i]);
    }

    libusb_free_device_list(devs, 1);
    libusb_exit(ctx);
    return 0;
}



