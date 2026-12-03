#!/usr/bin/env bash
# run_all.sh — автоматический прогон ЛР3 (блок 2.3): USB и типовые классы устройств
# Секции: [0] окружение, [1] сборка, [2]-[11] прогоны примеров и модификации
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/src"; BIN="$ROOT/bin"; RES="$ROOT/results"
mkdir -p "$BIN" "$RES"

log() { echo; echo "=== $* ==="; }

# --- [0] Окружение ---
log "[0] Окружение"
ls /usr/include/libusb-1.0/libusb.h >/dev/null 2>&1 || sudo apt-get install -y libusb-1.0-0-dev
CXX="g++"
CXXFLAGS="-std=c++17 -Wall -O2"
LDLIBS="-lusb-1.0 -pthread"
echo "g++: $($CXX --version | head -1)"

# --- [1] Сборка ---
log "[1] Сборка программ"
build() { echo "  ++ $1"; $CXX $CXXFLAGS "$SRC/$1" $LDLIBS -o "$BIN/${1%.cpp}"; }
build USB_Descriptors.cpp
build USB_Text.cpp
build USB_Filter.cpp
build USB_EndPoints_Scan.cpp
build USB_Bulk_Transfer.cpp
build USB_Async_Read.cpp
build USB_Thread_Read.cpp
build USB_Error_Handler.cpp
build USB_Controller.cpp
build USB_Controller_Monitor.cpp
echo "Сборка завершена без ошибок"

# --- [2] Дескрипторы устройств ---
log "[2] USB_Descriptors — перечисление устройств"
sudo "$BIN/USB_Descriptors" | tee "$RES/usb_descriptors.txt" || true

# --- [3] Строковые дескрипторы ---
log "[3] USB_Text — производитель/модель/серийник"
sudo "$BIN/USB_Text" | tee "$RES/usb_text.txt" || true

# --- [4] Фильтрация по классам ---
log "[4] USB_Filter — HID и Mass Storage"
sudo "$BIN/USB_Filter" | tee "$RES/usb_filter.txt" || true

# --- [5] Автопоиск endpoints ---
log "[5] USB_EndPoints_Scan — поиск Bulk-точек"
sudo "$BIN/USB_EndPoints_Scan" | tee "$RES/usb_endpoints.txt" || true

# --- [6] Синхронный Bulk-обмен ---
log "[6] USB_Bulk_Transfer — запись/чтение"
sudo "$BIN/USB_Bulk_Transfer" | tee "$RES/usb_bulk.txt" || true

# --- [7] Асинхронное чтение ---
log "[7] USB_Async_Read — асинхронный мониторинг (6 с)"
timeout 6 sudo "$BIN/USB_Async_Read" | tee "$RES/usb_async_read.txt" || true

# --- [8] Поток обработки событий ---
log "[8] USB_Thread_Read — фоновый поток (8 с)"
timeout 8 "$BIN/USB_Thread_Read" | tee "$RES/usb_thread_read.txt" || true

# --- [9] Ошибки и hotplug ---
log "[9] USB_Error_Handler — hotplug и статусы трансферов (8 с)"
timeout 8 sudo "$BIN/USB_Error_Handler" | tee "$RES/usb_error_handler.txt" || true

# --- [10] Шаблон USBController ---
log "[10] USB_Controller — оригинальный шаблон (7 с)"
timeout 7 sudo "$BIN/USB_Controller" | tee "$RES/usb_controller.txt" || true

# --- [11] Модификация: запрос-ответ о конфигурации ---
log "[11] USB_Controller_Monitor — основное задание (6 с)"
timeout 6 sudo "$BIN/USB_Controller_Monitor" | tee "$RES/usb_controller_monitor.txt" || true

log "[12] Готово. Результаты сохранены в $RES"
