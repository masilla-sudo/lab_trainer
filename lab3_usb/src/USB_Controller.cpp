#include <iostream>
#include <libusb-1.0/libusb.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <iostream>

class USBController {
public:
    USBController(uint16_t vid, uint16_t pid) : handle_(nullptr), vid_(vid), pid_(pid) {
        libusb_init(&ctx_);
    }

    ~USBController() {
        stop();
        libusb_exit(ctx_);
    }

    // Запуск фонового потока обработки событий
    void start() {
        running_ = true;
        event_thread_ = std::thread([this]() {
            while (running_) {
                struct timeval tv = {0, 100000};
                libusb_handle_events_timeout_completed(ctx_, &tv, nullptr);
            }
        });
        registerHotplug();
    }

    void stop() {
        running_ = false;
        if (event_thread_.joinable()) event_thread_.join();
        closeDevice();
    }

    // Асинхронная отправка данных
    void sendDataAsync(const std::vector<uint8_t>& data, uint8_t endpoint) {
        if (!handle_) return;

        struct libusb_transfer *transfer = libusb_alloc_transfer(0);
        // Резервируем буфер (нужно хранить его, пока трансфер не завершится)
        uint8_t* raw_buf = new uint8_t[data.size()];
        std::copy(data.begin(), data.end(), raw_buf);

        libusb_fill_bulk_transfer(transfer, handle_, endpoint, raw_buf, data.size(),
            [](struct libusb_transfer *t) {
                // CALLBACK: Срабатывает в event_thread_
                if (t->status == LIBUSB_TRANSFER_COMPLETED) {
                    std::cout << "[USB] Данные отправлены успешно." << std::endl;
                } else if (t->status == LIBUSB_TRANSFER_NO_DEVICE) {
                    std::cerr << "[USB] Устройство потеряно во время передачи!" << std::endl;
                }
                delete[] t->buffer; // Очистка временного буфера
                libusb_free_transfer(t);
            }, nullptr, 1000);

        if (libusb_submit_transfer(transfer) < 0) {
            delete[] raw_buf;
            libusb_free_transfer(transfer);
        }
    }

private:
    libusb_context* ctx_;
    libusb_device_handle* handle_;
    std::thread event_thread_;
    std::atomic<bool> running_{false};
    uint16_t vid_, pid_;

    void registerHotplug() {
        // Здесь регистрируется libusb_hotplug_register_callback
        // (см. предыдущий пример)
    }

    void closeDevice() {
        if (handle_) {
            libusb_release_interface(handle_, 0);
            libusb_close(handle_);
            handle_ = nullptr;
        }
    }
};

int main() {
    USBController myDevice(0x0458, 0x003a);
    myDevice.start();

    // Основной цикл программы
    while (true) {
        // 1. Мониторинг системы (CPU/RAM)
        // 2. Логика приложения
        // 3. Отправка команды устройству при необходимости:
         myDevice.sendDataAsync({0xAA, 0xBB}, 0x01);
		std::cout<< "Данные отправлены" <<std::endl;
        
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    return 0;
}
