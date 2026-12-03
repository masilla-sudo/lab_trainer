#include <libusb-1.0/libusb.h>
#include <iostream>

int main() {
    libusb_context *ctx = NULL;
    libusb_device **devs;
    libusb_init(&ctx);

    ssize_t count = libusb_get_device_list(ctx, &devs);
    for (ssize_t i = 0; i < count; i++) {
        libusb_device_descriptor desc;
        if (libusb_get_device_descriptor(devs[i], &desc) == 0) {
            std::cout << "VendorID: 0x" << std::hex << desc.idVendor 
                      << " | Class: 0x" << (int)desc.bDeviceClass << std::endl;
            
            // Если Class = 0, нужно смотреть в дескрипторы интерфейсов
        }
    }

    libusb_free_device_list(devs, 1);
    libusb_exit(ctx);
    return 0;
}




