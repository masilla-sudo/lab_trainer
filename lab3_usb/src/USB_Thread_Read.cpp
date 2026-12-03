#include <iostream>
#include <libusb-1.0/libusb.h>
#include <thread>
#include <atomic>
#include <chrono>

// Атомарный флаг для безопасного завершения потока извне
std::atomic<bool> usb_thread_run(true);

// Функция, которая будет работать в отдельном потоке
void usb_event_thread(libusb_context* ctx) {
    std::cout << "[USB Thread] Поток обработки событий запущен." << std::endl;
    
    while (usb_thread_run) {
        struct timeval tv = {0, 100000}; // Тайм-аут 100мс
        // Обрабатываем накопившиеся события (завершение трансферов и т.д.)
        libusb_handle_events_timeout_completed(ctx, &tv, nullptr);
    }
    
    std::cout << "[USB Thread] Поток завершен." << std::endl;
}

int main() {
    libusb_context* ctx = nullptr;
    if (libusb_init(&ctx) < 0) return 1;

    // 1. Запускаем поток обработки событий СРАЗУ после инициализации
    std::thread event_handler(usb_event_thread, ctx);

    // 2. Работаем с устройствами как обычно (открываем, отправляем асинхронно)
    libusb_device_handle* handle = libusb_open_device_with_vid_pid(ctx, 0x0458, 0x003a);
    
    if (handle) {
        std::cout << "[Main] Устройство открыто. Можно отправлять данные..." << std::endl;
        
        // Здесь можно вызывать libusb_submit_transfer (асинхронно)
        // Ответ придет в callback, который выполнится В КОНТЕКСТЕ usb_event_thread
        
        std::this_thread::sleep_for(std::chrono::seconds(5)); // Симуляция работы программы
        
        libusb_close(handle);
    } else {
        std::cerr << "[Main] Устройство не найдено." << std::endl;
    }

    // 3. ПРАВИЛЬНОЕ ЗАВЕРШЕНИЕ
    std::cout << "[Main] Остановка системы..." << std::endl;
    usb_thread_run = false; // Сигнал потоку закончить цикл
    
    if (event_handler.joinable()) {
        event_handler.join(); // Ждем физического завершения потока
    }

    libusb_exit(ctx);
    return 0;
}
