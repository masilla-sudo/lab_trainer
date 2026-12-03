#include <iostream>
#include <libusb-1.0/libusb.h>


//#define VENDOR_ID  0x1234  // Замените на ваш ID, например то, что вернул USB_Filter (0x0458)
//#define PRODUCT_ID 0x5678  // Замените на ваш ID, например то, что вернул USB_Filter (0x003a)

#define VENDOR_ID  0x0458  // Замените на ваш ID
#define PRODUCT_ID 0x003a  // Замените на ваш ID

#define ENDPOINT_OUT 0x01  // Адрес точки для записи (обычно 0x01)
#define ENDPOINT_IN  0x81  // Адрес точки для чтения (бит 7 всегда 1, т.е. 0x81)

int main() {
    libusb_context *ctx = nullptr;
    libusb_device_handle *handle = nullptr;

    if (libusb_init(&ctx) < 0) return 1;

    // 1. Открываем устройство
    handle = libusb_open_device_with_vid_pid(ctx, VENDOR_ID, PRODUCT_ID);
    if (!handle) {
        std::cerr << "Устройство не найдено или нет прав (sudo?)" << std::endl;
        return 1;
    }

    // 2. Отключаем драйвер ядра, если он занял интерфейс (например, HID)
    if (libusb_kernel_driver_active(handle, 0) == 1) {
        libusb_detach_kernel_driver(handle, 0);
    }

    // 3. Захватываем интерфейс №0
    if (libusb_claim_interface(handle, 0) < 0) {
        std::cerr << "Не удалось захватить интерфейс" << std::endl;
        return 1;
    }

    // 4. ПЕРЕДАЧА ДАННЫХ (ЗАПИСЬ)
    unsigned char data_to_send[] = {0x01, 0x02, 0x03, 0x04};
    int actual_length;
    int r = libusb_bulk_transfer(handle, ENDPOINT_OUT, data_to_send, sizeof(data_to_send), &actual_length, 1000);
    
    if (r == 0 && actual_length == sizeof(data_to_send)) {
        std::cout << "Данные успешно отправлены!" << std::endl;
    }

    // 5. ПРИЕМ ДАННЫХ (ЧТЕНИЕ)
    unsigned char buffer[64];
    r = libusb_bulk_transfer(handle, ENDPOINT_IN, buffer, sizeof(buffer), &actual_length, 5000);
    
    if (r == 0) {
        std::cout << "Получено байт: " << actual_length << std::endl;
        for(int i=0; i<actual_length; i++) printf("%02X ", buffer[i]);
        std::cout << std::endl;
    }

    // 6. ОЧИСТКА
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);

    return 0;
}
