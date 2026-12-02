#!/bin/bash
# run_all.sh — компиляция и запуск всех программ блока 2.1
# с сохранением выводов в папку results/ для отчёта.
# Запуск:  bash run_all.sh   (из каталога lab14_monitor/)

set -e
mkdir -p results

echo "=== [0] Окружение ==="
sudo apt install -y libudev-dev g++ | tee results/install.txt || sudo dpkg -i libudev-dev*.deb | tee results/install.txt

echo "=== [1] CPU ==="
g++ src/CPU_Base.cpp -o src/CPU_Base
g++ src/CPU_Core.cpp -o src/CPU_Core
g++ src/CPU_Info.cpp -o src/CPU_Info
g++ src/CPUID.cpp -o src/CPUID
g++ -std=c++17 src/CPU_Cache1.cpp -o src/CPU_Cache1
g++ src/CPU_Cache_Simple.cpp -o src/CPU_Cache_Simple

./src/CPU_Base          | tee results/CPU_Base.txt
./src/CPU_Core          | tee results/CPU_Core.txt
./src/CPU_Info          | tee results/CPU_Info.txt
./src/CPUID             | tee results/CPUID.txt
./src/CPU_Cache1        | tee results/CPU_Cache1.txt
./src/CPU_Cache_Simple  | tee results/CPU_Cache_Simple.txt

echo "=== [2] Устройства и датчики ==="
g++ src/usb_list.cpp -o src/usb_list -ludev
g++ src/hwmon_temp.cpp -o src/hwmon_temp -ludev
g++ src/udev_monitor.cpp -o src/udev_monitor -ludev -pthread

./src/usb_list    | tee results/usb_list.txt
./src/hwmon_temp  | tee results/hwmon_temp.txt

# Монитор подключений запускаем отдельно: он ждёт событий.
# В отдельном терминале:  ./src/udev_monitor   (Ctrl+C для выхода)
# Событие "подключено" появится при подключении флешки/диска к VM.

echo "=== [3] Память и диски ==="
g++ src/RAM_Info.cpp -o src/RAM_Info
g++ src/HDD_Info.cpp -o src/HDD_Info
g++ -std=c++17 src/SystemMonitor.cpp -o src/SystemMonitor

./src/RAM_Info       | tee results/RAM_Info.txt
./src/HDD_Info       | tee results/HDD_Info.txt
./src/SystemMonitor  | tee results/SystemMonitor.txt

echo "=== [4] Сеть ==="
g++ src/System_Net_Monitor.cpp -o src/System_Net_Monitor
./src/System_Net_Monitor | tee results/System_Net_Monitor.txt

echo "=== [5] Творческое задание: собственный монитор ==="
g++ -std=c++17 src/System_Monitor.cpp -o src/System_Monitor
./src/System_Monitor | tee results/System_Monitor_run.txt
cp monitor.log results/monitor.log

echo "Готово. Все выводы в results/."
