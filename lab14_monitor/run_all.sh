#!/bin/bash
# run_all.sh — компиляция и запуск всех программ блока 2.1
# с сохранением выводов в папку results/ для отчёта.
# Запуск:  bash run_all.sh

set -e
mkdir -p results

echo "=== [0] Окружение ==="
sudo apt install -y libudev-dev g++ | tee results/install.txt || sudo dpkg -i libudev-dev*.deb | tee results/install.txt

echo "=== [1] CPU ==="
g++ CPU_Base.cpp -o CPU_Base
g++ CPU_Core.cpp -o CPU_Core
g++ CPU_Info.cpp -o CPU_Info
g++ CPUID.cpp -o CPUID
g++ -std=c++17 CPU_Cache1.cpp -o CPU_Cache1
g++ CPU_Cache_Simple.cpp -o CPU_Cache_Simple

./CPU_Base          | tee results/CPU_Base.txt
./CPU_Core          | tee results/CPU_Core.txt
./CPU_Info          | tee results/CPU_Info.txt
./CPUID             | tee results/CPUID.txt
./CPU_Cache1        | tee results/CPU_Cache1.txt
./CPU_Cache_Simple  | tee results/CPU_Cache_Simple.txt

echo "=== [2] Устройства и датчики ==="
g++ usb_list.cpp -o usb_list -ludev
g++ hwmon_temp.cpp -o hwmon_temp
g++ udev_monitor.cpp -o udev_monitor -ludev -pthread

./usb_list    | tee results/usb_list.txt
./hwmon_temp  | tee results/hwmon_temp.txt

# Монитор подключений запускаем отдельно: он ждёт событий.
# В отдельном терминале:  ./udev_monitor   (Ctrl+C для выхода)
# Событие "подключено" появится при подключении флешки/диска к VM.

echo "=== [3] Память и диски ==="
g++ RAM_Info.cpp -o RAM_Info
g++ HDD_Info.cpp -o HDD_Info
g++ -std=c++17 SystemMonitor.cpp -o SystemMonitor

./RAM_Info       | tee results/RAM_Info.txt
./HDD_Info       | tee results/HDD_Info.txt
./SystemMonitor  | tee results/SystemMonitor.txt

echo "=== [4] Сеть ==="
g++ System_Net_Monitor.cpp -o System_Net_Monitor
./System_Net_Monitor | tee results/System_Net_Monitor.txt

echo "=== [5] Творческое задание: собственный монитор ==="
g++ -std=c++17 System_Monitor.cpp -o System_Monitor
./System_Monitor | tee results/System_Monitor_run.txt
cp monitor.log results/monitor.log

echo "Готово. Все выводы в results/."