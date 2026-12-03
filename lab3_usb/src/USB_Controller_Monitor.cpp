// USB_Controller_Monitor.cpp — основное задание ЛР3 (блок 2.3)
// Модификация шаблона USBController: по ASCII-запросу от внешнего устройства
// (RAM / CPU / DISK / RES) программа формирует ответ о параметрах конфигурации
// системы и асинхронно отправляет его обратно через Bulk-передачу.
//
// Архитектура (по методичке):
//   1) Main Thread (логика) — ожидание устройства, сборка ответов, завершение;
//   2) USB Event Thread     — libusb_handle_events_timeout_completed, здесь
//                              срабатывают все callback-функции;
//   3) Hotplug Module       — уведомления о подключении/извлечении устройства;
//   4) System Monitor       — sysinfo (RAM/CPU) и statvfs (диск), ioctl fb0 (RES).
//
// Что устранено относительно шаблона и примеров:
//   - registerHotplug реализован по-настоящему (был заглушкой «см. пример»);
//   - обработчик Ctrl+C через signal + atomic (в USB_Async_Read флаг не атомарный
//     и обработчика сигнала не было);
//   - перед claim_interface отключается активный драйвер ядра (как в
//     USB_Bulk_Transfer — в шаблоне проверки не было);
//   - конечные точки не «зашиты», а находятся автопоиском (USB_EndPoints_Scan);
//   - буфер ответа передаётся трансферу в куче (new[]/delete[]) — принцип
//     «буфер живёт дольше стекового кадра», как в Chat_AIO V2 (блок 2.2).

#include <iostream>
#include <libusb-1.0/libusb.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <string>
#include <cstring>
#include <csignal>
#include <sstream>
#include <sys/sysinfo.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/fb.h>

std::atomic<bool> keep_running(true);

static void on_sigint(int) {
    keep_running = false;   // обработчик только ставит флаг, реальная уборка — в stop()
}

// ---------- System Monitor: сборка ответа (методы ЛР1) ----------
static std::string build_response(const std::string& cmd) {
    std::ostringstream out;
    if (cmd == "RAM") {
        struct sysinfo si;
        if (sysinfo(&si) == 0) {
            double total = (double)si.totalram * si.mem_unit / (1024.0 * 1024 * 1024);
            double fr    = (double)si.freeram  * si.mem_unit / (1024.0 * 1024 * 1024);
            out << "RAM: total " << total << " GB, free " << fr << " GB";
        } else {
            out << "RAM: sysinfo failed";
        }
    } else if (cmd == "CPU") {
        struct sysinfo si;
        long cores = sysconf(_SC_NPROCESSORS_ONLN);
        if (sysinfo(&si) == 0) {
            // loads[0]/[1]/[2] — средняя загрузка за 1/5/15 минут (см. ЛР1)
            double load5 = si.loads[1] / 65536.0; // 1 << SI_LOAD_SHIFT
            out << "CPU: cores " << cores << ", load(5min) " << load5;
        } else {
            out << "CPU: sysinfo failed";
        }
    } else if (cmd == "DISK") {
        struct statvfs ds;
        if (statvfs("/", &ds) == 0) {
            double total = (double)ds.f_blocks * ds.f_frsize / (1024.0 * 1024 * 1024);
            double avail = (double)ds.f_bavail * ds.f_frsize / (1024.0 * 1024 * 1024);
            out << "DISK: total " << total << " GB, available " << avail << " GB";
        } else {
            out << "DISK: statvfs failed";
        }
    } else if (cmd == "RES") {
        int fd = open("/dev/fb0", O_RDONLY);
        if (fd == -1) {
            out << "RES: N/A (no framebuffer device)"; // в devcontainer /dev/fb0 нет
        } else {
            struct fb_var_screeninfo vinfo;
            std::memset(&vinfo, 0, sizeof(vinfo));
            if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) == 0) {
                out << "RES: " << vinfo.xres << "x" << vinfo.yres
                    << ", " << vinfo.bits_per_pixel << "bpp";
            } else {
                out << "RES: ioctl error";
            }
            close(fd);
        }
    } else {
        out << "ERR: unknown command '" << cmd << "' (use RAM/CPU/DISK/RES)";
    }
    out << "\n";
    return out.str();
}

// ---------- Автопоиск Bulk-точек (из USB_EndPoints_Scan) ----------
struct UsbEndpoints {
    uint8_t bulk_in = 0;
    uint8_t bulk_out = 0;
    uint16_t max_packet_size = 0;
};

static UsbEndpoints find_endpoints(libusb_device* dev) {
    UsbEndpoints found;
    libusb_config_descriptor* config;
    if (libusb_get_active_config_descriptor(dev, &config) < 0) return found;
    for (int i = 0; i < config->bNumInterfaces; i++) {
        const libusb_interface* inter = &config->interface[i];
        for (int j = 0; j < inter->num_altsetting; j++) {
            const libusb_interface_descriptor* inter_desc = &inter->altsetting[j];
            for (int k = 0; k < inter_desc->bNumEndpoints; k++) {
                const libusb_endpoint_descriptor* ep = &inter_desc->endpoint[k];
                if ((ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK) == LIBUSB_TRANSFER_TYPE_BULK) {
                    if (ep->bEndpointAddress & LIBUSB_ENDPOINT_IN) {
                        found.bulk_in = ep->bEndpointAddress;
                        found.max_packet_size = ep->wMaxPacketSize;
                    } else {
                        found.bulk_out = ep->bEndpointAddress;
                    }
                }
            }
        }
    }
    libusb_free_config_descriptor(config);
    return found;
}

// ---------- Модифицированный контроллер ----------
class USBControllerMonitor {
public:
    USBControllerMonitor(uint16_t vid, uint16_t pid) : vid_(vid), pid_(pid) {
        libusb_init(&ctx_);
    }
    ~USBControllerMonitor() {
        stop();
        libusb_exit(ctx_);
    }

    bool openDevice() {
        if (handle_) return true;   // уже открыт — не открываем повторно
        handle_ = libusb_open_device_with_vid_pid(ctx_, vid_, pid_);
        if (!handle_) return false;

        // Отключаем драйвер ядра, если он занял интерфейс (как в USB_Bulk_Transfer)
        if (libusb_kernel_driver_active(handle_, 0) == 1) {
            libusb_detach_kernel_driver(handle_, 0);
        }
        if (libusb_claim_interface(handle_, 0) < 0) {
            std::cerr << "[Monitor] Не удалось захватить интерфейс" << std::endl;
            libusb_close(handle_);
            handle_ = nullptr;
            return false;
        }

        eps_ = find_endpoints(libusb_get_device(handle_));
        if (!eps_.bulk_in || !eps_.bulk_out) {
            std::cerr << "[Monitor] Bulk-точки не найдены — устройство их не поддерживает"
                      << std::endl;
            libusb_release_interface(handle_, 0);
            libusb_close(handle_);
            handle_ = nullptr;
            return false;
        }
        std::cout << "[Monitor] Устройство открыто. Bulk IN=0x" << std::hex
                  << (int)eps_.bulk_in << ", OUT=0x" << (int)eps_.bulk_out
                  << ", MaxPacket=" << std::dec << eps_.max_packet_size << std::endl;
        return true;
    }

    void closeDevice() {
        if (rx_transfer_) {
            libusb_cancel_transfer(rx_transfer_);
            libusb_free_transfer(rx_transfer_);
            rx_transfer_ = nullptr;
        }
        if (handle_) {
            libusb_release_interface(handle_, 0);
            libusb_close(handle_);
            handle_ = nullptr;
        }
    }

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
        if (!running_.exchange(false)) return;
        closeDevice();
        if (event_thread_.joinable()) event_thread_.join();
    }

    // Запуск непрерывного приёма запросов
    void startListening() {
        rx_transfer_ = libusb_alloc_transfer(0);
        rx_buffer_.resize(64);
        libusb_fill_bulk_transfer(rx_transfer_, handle_, eps_.bulk_in,
                                  rx_buffer_.data(), rx_buffer_.size(),
                                  &USBControllerMonitor::rx_callback_static, this, 5000);
        int r = libusb_submit_transfer(rx_transfer_);
        if (r < 0) {
            std::cerr << "[Monitor] Ошибка запуска приёма: "
                      << libusb_error_name(r) << std::endl;
        }
    }

    // Асинхронная отправка ответа (буфер в куче, освобождается в callback)
    void sendDataAsync(const std::string& response) {
        if (!handle_) return;
        struct libusb_transfer* transfer = libusb_alloc_transfer(0);
        uint8_t* raw_buf = new uint8_t[response.size()];
        std::memcpy(raw_buf, response.data(), response.size());

        libusb_fill_bulk_transfer(transfer, handle_, eps_.bulk_out,
                                  raw_buf, response.size(),
                                  &USBControllerMonitor::tx_callback_static, nullptr, 1000);
        int r = libusb_submit_transfer(transfer);
        if (r < 0) {
            std::cerr << "[Monitor] Ошибка отправки: " << libusb_error_name(r) << std::endl;
            delete[] raw_buf;
            libusb_free_transfer(transfer);
        }
    }

private:
    // Callback приёма: накапливаем строку до '\n', затем формируем ответ
    static void LIBUSB_CALL rx_callback_static(struct libusb_transfer* t) {
        auto* self = static_cast<USBControllerMonitor*>(t->user_data);
        switch (t->status) {
            case LIBUSB_TRANSFER_COMPLETED: {
                self->partial_.append(reinterpret_cast<char*>(t->buffer), t->actual_length);
                size_t pos;
                while ((pos = self->partial_.find('\n')) != std::string::npos) {
                    std::string cmd = self->partial_.substr(0, pos);
                    self->partial_.erase(0, pos + 1);
                    // обрезаем \r, если он есть
                    if (!cmd.empty() && cmd.back() == '\r') cmd.pop_back();
                    if (cmd.empty()) continue;
                    std::cout << "[Monitor] Запрос: " << cmd << std::endl;
                    self->sendDataAsync(build_response(cmd));
                }
                if (keep_running) libusb_submit_transfer(t); // непрерывный приём
                break;
            }
            case LIBUSB_TRANSFER_NO_DEVICE:
                std::cerr << "[Monitor] Устройство извлечено — приём остановлен" << std::endl;
                break;
            case LIBUSB_TRANSFER_TIMED_OUT:
                if (keep_running) libusb_submit_transfer(t); // тихо повторяем
                break;
            case LIBUSB_TRANSFER_STALL:
                std::cerr << "[Monitor] STALL: точка заблокирована (libusb_clear_halt)" << std::endl;
                if (keep_running) libusb_submit_transfer(t);
                break;
            default:
                std::cerr << "[Monitor] Статус трансфера: " << t->status << std::endl;
                break;
        }
    }

    // Callback отправки: буфер и трансфер освобождаются здесь же
    static void LIBUSB_CALL tx_callback_static(struct libusb_transfer* t) {
        if (t->status == LIBUSB_TRANSFER_COMPLETED) {
            std::cout << "[Monitor] Ответ отправлен (" << t->actual_length << " байт)"
                      << std::endl;
        } else {
            std::cerr << "[Monitor] Отправка не выполнена, статус " << t->status << std::endl;
        }
        delete[] t->buffer;
        libusb_free_transfer(t);
    }

    void registerHotplug() {
        libusb_hotplug_register_callback(ctx_,
            static_cast<libusb_hotplug_event>(LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED |
                                              LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT),
            LIBUSB_HOTPLUG_ENUMERATE,
            vid_, pid_, LIBUSB_HOTPLUG_MATCH_ANY,
            &USBControllerMonitor::hotplug_callback_static, nullptr, &hp_handle_);
    }

    static int LIBUSB_CALL hotplug_callback_static(libusb_context*, libusb_device*,
                                                   libusb_hotplug_event event, void*) {
        if (event == LIBUSB_HOTPLUG_EVENT_DEVICE_ARRIVED) {
            std::cout << "--- ПОДКЛЮЧЕНО НОВОЕ УСТРОЙСТВО ---" << std::endl;
        } else if (event == LIBUSB_HOTPLUG_EVENT_DEVICE_LEFT) {
            std::cout << "--- УСТРОЙСТВО ИЗВЛЕЧЕНО ---" << std::endl;
        }
        return 0;
    }

    libusb_context* ctx_ = nullptr;
    libusb_device_handle* handle_ = nullptr;
    libusb_hotplug_callback_handle hp_handle_ {};
    struct libusb_transfer* rx_transfer_ = nullptr;
    std::vector<unsigned char> rx_buffer_;
    std::string partial_;                    // аккумулятор входной строки
    UsbEndpoints eps_;
    std::thread event_thread_;
    std::atomic<bool> running_ {false};
    uint16_t vid_, pid_;
};

int main(int argc, char* argv[]) {
    std::signal(SIGINT, on_sigint);

    uint16_t vid = 0x0458, pid = 0x003a;   // по умолчанию — USB Tablet VirtualBox
    if (argc >= 3) {
        vid = static_cast<uint16_t>(std::strtoul(argv[1], nullptr, 16));
        pid = static_cast<uint16_t>(std::strtoul(argv[2], nullptr, 16));
    }

    USBControllerMonitor monitor(vid, pid);
    monitor.start();

    // Ждём устройство (в ВМ оно может быть занято системой или отсутствовать)
    while (keep_running && !monitor.openDevice()) {
        std::cout << "[Monitor] Устройство " << std::hex << vid << ":" << pid
                  << " недоступно, ожидаю hotplug... (Ctrl+C для выхода)" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    if (keep_running && monitor.openDevice()) {
        monitor.startListening();
        std::cout << "[Monitor] Ожидание запросов (RAM/CPU/DISK/RES). Ctrl+C — выход."
                  << std::endl;
        while (keep_running) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    std::cout << "[Monitor] Завершение работы..." << std::endl;
    return 0;
}
