#!/usr/bin/env bash
# run_all.sh - автоматический прогон ЛР4 (блок 2.5): контроль ошибок (CRC и код Хэмминга)
# Секции: [0] окружение, [1] сборка, [2]-[7] прогоны шести программ
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
SRC="$ROOT/src"; BIN="$ROOT/bin"; RES="$ROOT/results"
mkdir -p "$BIN" "$RES"
log(){ echo; echo "=== $* ==="; }

log "[0] Окружение"
CXX="g++"
CXXFLAGS="-std=c++17 -Wall -O2"
echo "g++: $($CXX --version | head -1)"

log "[1] Сборка программ"
build(){ echo "  ++ $1"; $CXX $CXXFLAGS "$SRC/$1" -o "$BIN/${1%.cpp}"; }
build CRC_Calc.cpp
build CRC_Check.cpp
build Hamming_Encode.cpp
build Hamming_Decode.cpp
build Hamming_Enhanced.cpp
build Serial_CRC_Frame.cpp
echo "Сборка завершена без ошибок"

log "[2] CRC_Calc - вычисление CRC побитовой модуль-2 арифметикой"
"$BIN/CRC_Calc" | tee "$RES/crc_calc.txt"

log "[3] CRC_Check - обнаружение ошибок приёмником"
"$BIN/CRC_Check" | tee "$RES/crc_check.txt"

log "[4] Hamming_Encode - кодирование (15,11)"
"$BIN/Hamming_Encode" | tee "$RES/hamming_encode.txt"

log "[5] Hamming_Decode - синдром, таблица, коррекция"
"$BIN/Hamming_Decode" | tee "$RES/hamming_decode.txt"

log "[6] Hamming_Enhanced - код Хэмминга + бит чётности"
"$BIN/Hamming_Enhanced" | tee "$RES/hamming_enhanced.txt"

log "[7] Serial_CRC_Frame - кадры с CRC-16 через RS-232C (pty)"
"$BIN/Serial_CRC_Frame" | tee "$RES/serial_crc_frame.txt"

log "[8] Готово. Результаты сохранены в $RES"
