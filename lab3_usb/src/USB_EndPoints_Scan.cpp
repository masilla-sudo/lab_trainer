#include <iostream>
#include <libusb-1.0/libusb.h>
#include <vector>

struct UsbEndpoints {
    uint8_t bulk_in = 0;
    uint8_t bulk_out = 0;
    uint16_t max_packet_size = 0;
};

UsbEndpoints find_endpoints(libusb_device *dev) {
    UsbEndpoints found;
    libusb_config_descriptor *config;
    
    if (libusb_get_active_config_descriptor(dev, &config) < 0) return found;

    // Перебираем интерфейсы (обычно используем первый - 0)
    for (int i = 0; i < config->bNumInterfaces; i++) {
        const libusb_interface *inter = &config->interface[i];
        
        for (int j = 0; j < inter->num_altsetting; j++) {
            const libusb_interface_descriptor *inter_desc = &inter->altsetting[j];
            
            // Перебираем конечные точки интерфейса
            for (int k = 0; k < inter_desc->bNumEndpoints; k++) {
                const libusb_endpoint_descriptor *ep_desc = &inter_desc->endpoint[k];

                // Проверяем, является ли точка Bulk (0x02)
                if ((ep_desc->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_BULK) {
                    
                    // Проверяем направление (битовая маска LIBUSB_ENDPOINT_IN = 0x80)
                    if (ep_desc->bEndpointAddress & LIBUSB_ENDPOINT_IN) {
                        found.bulk_in = ep_desc->bEndpointAddress;
                        found.max_packet_size = ep_desc->wMaxPacketSize;
                    } else {
                        found.bulk_out = ep_desc->bEndpointAddress;
                    }
                }
            }
        }
    }

    libusb_free_config_descriptor(config);
    return found;
}

int main() {
    libusb_init(nullptr);
    
    // Открываем конкретное устройство (пример ID)
    libusb_device_handle *handle = libusb_open_device_with_vid_pid(nullptr, 0x0458, 0x003a);
    
    if (handle) {
        libusb_device *dev = libusb_get_device(handle);
        UsbEndpoints eps = find_endpoints(dev);

        if (eps.bulk_in && eps.bulk_out) {
            std::cout << "Найдена пара Bulk Endpoints:" << std::endl;
            std::cout << "  Вход (IN):  0x" << std::hex << (int)eps.bulk_in << std::endl;
            std::cout << "  Выход (OUT): 0x" << std::hex << (int)eps.bulk_out << std::endl;
            std::cout << "  Max Packet: " << std::dec << eps.max_packet_size << " bytes" << std::endl;
            
            // Теперь можно использовать eps.bulk_in и eps.bulk_out в libusb_bulk_transfer
        } else {
            std::cout << "Подходящие Bulk точки не найдены." << std::endl;
        }
        
        libusb_close(handle);
    } else {
        std::cerr << "Устройство не подключено." << std::endl;
    }

    libusb_exit(nullptr);
    return 0;
}
