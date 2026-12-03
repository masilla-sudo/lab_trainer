#include <iostream>
#include <vector>
#include <libusb-1.0/libusb.h>
#include <signal.h>

#define VENDOR_ID  0x0458  // Замените на ваш ID
#define PRODUCT_ID 0x003a  // Замените на ваш ID


bool keep_running = true;

libusb_hotplug_callback_handle hp_handle;

// // Функция обратного вызова (Callback) определения подключения/отключения устройства
int LIBUSB_CALL hotplug_callback(libusb_context *ctx, libusb_device *dev, 
                                 libusb_hotplug_event event, void *user_data) {
    if (event == LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT) {
        std::cout << "--- УСТРОЙСТВО ИЗВЛЕЧЕНО ---" << std::endl;
        // Здесь можно выставить флаг для основного потока, чтобы он закрыл handle
    } else if (event == LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED) {
        std::cout << "--- ПОДКЛЮЧЕНО НОВОЕ УСТРОЙСТВО ---" << std::endl;
    }
    return 0;
}


// Функция обратного вызова (Callback) организации передачи данных
void LIBUSB_CALL cb_transfer(struct libusb_transfer *transfer) {

    switch (transfer->status) {
        case LIBUSB_TRANSFER_COMPLETED:
            // Успех! Обрабатываем данные (transfer->actual_length)
			std::cout << "Получено данных: " << transfer->actual_length << " байт: ";
	        for (int i = 0; i < transfer->actual_length; i++) {
    	        printf("%02X ", transfer->buffer[i]);
        	}
	        std::cout << std::endl;
	    // ВАЖНО: Переотправляем трансфер, чтобы чтение было непрерывным
    		if (keep_running) {
		        libusb_submit_transfer(transfer);
    		}
            break;

        case LIBUSB_TRANSFER_NO_DEVICE:
            std::cerr << "Критическая ошибка: Устройство извлечено физически." << std::endl;
            // НЕ ПЕРЕОТПРАВЛЯЕМ трансфер. Нужно закрывать handle.
            break;

        case LIBUSB_TRANSFER_TIMED_OUT:
            std::cerr << "Таймаут: Устройство не ответило вовремя." << std::endl;
            // Можно попробовать отправить запрос снова, если это уместно
            break;

        case LIBUSB_TRANSFER_STALL:
            std::cerr << "Ошибка STALL: Конечная точка заблокирована." << std::endl;
            // Часто лечится вызовом libusb_clear_halt(handle, endpoint)
            break;

        case LIBUSB_TRANSFER_CANCELLED:
            std::cout << "Передача отменена программно." << std::endl;
            break;
        default:
            std::cerr << "Неизвестная ошибка: " << transfer->status << std::endl;
            break;
    }

}

int main() {
    libusb_context *ctx = nullptr;
    libusb_device_handle *handle = nullptr;
    libusb_init(&ctx);

    handle = libusb_open_device_with_vid_pid(ctx, VENDOR_ID, PRODUCT_ID); 
    if (!handle) return 1;

    libusb_claim_interface(handle, 0);

    // 1. Выделяем память под трансфер
    struct libusb_transfer *transfer = libusb_alloc_transfer(0);

    // Буфер для данных
    std::vector<unsigned char> buffer(64);

	libusb_hotplug_register_callback(ctx, 
    (libusb_hotplug_event)(LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED | LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT),
    LIBUSB_HOTPLUG_ENUMERATE, 
    VENDOR_ID, PRODUCT_ID, LIBUSB_HOTPLUG_MATCH_ANY,
    hotplug_callback, nullptr, &hp_handle);

    // 2. Заполняем трансфер (для Bulk или Interrupt)
    libusb_fill_bulk_transfer(transfer, handle,
                               0x81,           // Endpoint IN
                               buffer.data(),  // Куда писать
                               buffer.size(),  // Размер буфера
                               cb_transfer,    // Наш callback
                               nullptr,        // Пользовательские данные
                               5000);          // Таймаут мс

    // 3. Отправляем в очередь выполнения с проверкой на наличие ошибки в ходе передачи
   	int r = libusb_submit_transfer(transfer);
	if (r == LIBUSB_ERROR_NO_DEVICE) {
	    std::cerr << "Ошибка: Устройство отключено!" << std::endl;
	    // Очищаем ресурсы и останавливаем логику работы с этим устройством
	} else if (r < 0) {
	    std::cerr << "Ошибка отправки: " << libusb_error_name(r) << std::endl;
	}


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
