# Makefile — Self-Balancing Robot (Git Bash on Windows)
# Catatan: Gunakan `python -m platformio` agar terhindar dari blokir `pio.exe` oleh Windows App Control.

SHELL := bash
.DEFAULT_GOAL := help

PIO_PEN_PY := /c/Users/raina/.platformio/penv/Scripts/python.exe
PIO := $(shell "$(PIO_PEN_PY)" -m platformio --version >/dev/null 2>&1 && echo "$(PIO_PEN_PY) -m platformio" || echo "python -m platformio")
PY  := python

.PHONY: help build upload monitor um clean devices \
        mode-main mode-imu mode-motor \
        upload-main upload-imu upload-motor \
        sim bench cad

help:
	@echo "=== Self-Balancing Robot — Perintah Makefile (Git Bash) ==="
	@echo "  make build         - Compile firmware sesuai mode aktif di platformio.ini"
	@echo "  make upload        - Compile & upload ke ESP32"
	@echo "  make monitor       - Buka Serial Monitor (115200 baud)"
	@echo "  make um            - Upload lalu langsung buka Serial Monitor"
	@echo "  make clean         - Bersihkan file build (.pio/build)"
	@echo "  make devices       - Cek port COM ESP32 yang terdeteksi"
	@echo ""
	@echo "  make upload-imu    - Pindah mode ke test/test_imu lalu upload"
	@echo "  make upload-motor  - Pindah mode ke test/test_motor lalu upload"
	@echo "  make upload-main   - Pindah mode ke src (robot balancing) lalu upload"
	@echo ""
	@echo "  make sim           - Jalankan Simulasi 3D WebGL (http://127.0.0.1:8765)"
	@echo "  make bench         - Jalankan benchmark fisika & ekspor grafik sim/output/"
	@echo "  make cad           - Generate ulang 6 file STL v2 di cad/stl/"

build:
	$(PIO) run

upload:
	$(PIO) run --target upload

monitor:
	$(PIO) device monitor

um:
	$(PIO) run --target upload --target monitor

clean:
	$(PIO) run --target clean

devices:
	$(PIO) device list

mode-main:
	@$(PY) -c "import re, pathlib; p=pathlib.Path('platformio.ini'); t=p.read_text(); t=re.sub(r'^src_dir\s*=.*', 'src_dir = src', t, flags=re.M); p.write_text(t); print('[MODE] src_dir = src (Firmware Utama)')"

mode-imu:
	@$(PY) -c "import re, pathlib; p=pathlib.Path('platformio.ini'); t=p.read_text(); t=re.sub(r'^src_dir\s*=.*', 'src_dir = test/test_imu', t, flags=re.M); p.write_text(t); print('[MODE] src_dir = test/test_imu')"

mode-motor:
	@$(PY) -c "import re, pathlib; p=pathlib.Path('platformio.ini'); t=p.read_text(); t=re.sub(r'^src_dir\s*=.*', 'src_dir = test/test_motor', t, flags=re.M); p.write_text(t); print('[MODE] src_dir = test/test_motor')"

upload-main: mode-main upload
upload-imu: mode-imu upload
upload-motor: mode-motor upload

sim:
	$(PY) sim/server_3d.py

bench:
	$(PY) sim/run_benchmarks.py

cad:
	$(PY) C:/Users/raina/.gemini/antigravity/brain/f68826ee-0303-4f5c-a51b-78a650c4ab42/scratch/build_chassis_stl.py
