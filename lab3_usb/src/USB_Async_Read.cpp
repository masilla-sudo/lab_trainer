#include <iostream>
#include <vector>
#include <libusb-1.0/libusb.h>
#include <signal.h>

bool keep_running = true;

// Функция обратного вызова (Callback)
void LIBUSB_CALL cb_transfer(struct libusb_transfer *transfer) {
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        std::cout << "Получено данных: " << transfer->actual_length << " байт: ";
        for (int i = 0; i < transfer->actual_length; i++) {
            printf("%02X ", transfer->buffer[i]);
        }
        std::cout << std::endl;
    } else {
        std::cerr << "Ошибка трансфера: " << transfer->status << std::endl;
    }

    // ВАЖНО: Переотправляем трансфер, чтобы чтение было непрерывным
    if (keep_running) {
        libusb_submit_transfer(transfer);
    }
}

int main() {
    libusb_context *ctx = nullptr;
    libusb_device_handle *handle = nullptr;
    libusb_init(&ctx);

    handle = libusb_open_device_with_vid_pid(ctx, 0x0458, 0x003a); // Замените ID
    if (!handle) return 1;

    libusb_claim_interface(handle, 0);

    // 1. Выделяем память под трансфер
    struct libusb_transfer *transfer = libusb_alloc_transfer(0);
    
    // Буфер для данных
    std::vector<unsigned char> buffer(64); 

    // 2. Заполняем трансфер (для Bulk или Interrupt)
    libusb_fill_bulk_transfer(transfer, handle, 
                               0x81,           // Endpoint IN
                               buffer.data(),  // Куда писать
                               buffer.size(),  // Размер буфера
                               cb_transfer,    // Наш callback
                               nullptr,        // Пользовательские данные
                               5000);          // Таймаут мс

    // 3. Отправляем в очередь выполнения
    libusb_submit_transfer(transfer);

    std::cout << "Запущен асинхронный мониторинг. Нажмите Ctrl+C для выхода..." << std::endl;

    // 4. ГЛАВНЫЙ ЦИКЛ ОБРАБОТКИ
    // Здесь ваша программа может делать что угодно (GUI, логика), 
    // но нужно периодически давать libusb обработать события.
    while (keep_running) {
        struct timeval tv = {0, 100000}; // Ждать 100мс
        libusb_handle_events_timeout_completed(ctx, &tv, nullptr);
        
        // Пример: делаем полезную работу в основном потоке
        // std::cout << "Работаем..." << std::endl;
    }

    // Очистка
    libusb_cancel_transfer(transfer);
    libusb_free_transfer(transfer);
    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);

    return 0;
}
