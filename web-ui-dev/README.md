# Pengembangan Web UI Self-Balancing Robot (`web-ui-dev`)

Folder ini adalah ruang kerja terpisah di branch `development-ui-web` untuk merancang ulang tampilan Web Remote Control & PID Tuning ESP32 **tanpa mengubah** file UI lama di `include/web_ui.h` maupun simulator di `sim/viewer_3d.html`.

> **Catatan aset:** Pada versi lama (`include/web_ui.h`), seluruh HTML, CSS, dan JavaScript tertanam inline di satu file C++ tanpa gambar eksternal agar ringan di Flash ESP32. Di folder ini, CSS dan JS sudah dipisahkan agar nyaman diedit, dan folder `assets/` disediakan bila ingin menambah ikon/gambar baru.

## Struktur Folder

```text
web-ui-dev/
├── index.html          # Struktur layout HTML utama (Drive Cockpit + Config Panel)
├── style.css           # Styling tampilan, warna, grid, dan responsive portrait/landscape
├── app.js              # Logika tombol multi-touch, keyboard, WebSocket ESP32 + Local Preview Mock
├── assets/             # Tempat menaruh aset tambahan (ikon SVG, gambar, dll.)
├── preview_server.py   # Server HTTP lokal ringan (no-cache) untuk live preview di browser laptop
├── export_to_header.py # Script bantu untuk menggabungkan ulang ke format header C++ PROGMEM nanti
└── README.md           # Panduan ini
```

## Cara Local Preview di Laptop (Tanpa Push ke GitHub)

### Opsi 1 — Lewat Local Preview Server (Disarankan)
Jalankan dari folder root repository:

```bash
python web-ui-dev/preview_server.py
```

Browser akan otomatis membuka `http://127.0.0.1:5500/`.  
Setiap kali kamu mengedit `index.html`, `style.css`, atau `app.js`, cukup simpan file (`Ctrl+S`) lalu **refresh browser (`F5`)** — server sudah memakai header `no-cache` sehingga perubahan langsung terlihat.

### Opsi 2 — Buka Langsung di Browser
Klik dua kali file `web-ui-dev/index.html` (atau tarik ke tab Chrome/Edge).

### Mode Preview Otomatis & Uji Langsung ke ESP32
- Saat dibuka secara lokal (`file://`, `localhost`, atau `127.0.0.1`), `app.js` otomatis masuk ke **Preview Mode** (`WS: Preview`) dengan data telemetri simulasi 10 Hz dan nilai default dari `include/config.h` agar tombol **MAJU/MUNDUR/KIRI/KANAN** (atau `WASD` / tombol panah), **Kelajuan**, dan panel **Konfigurasi** langsung bisa diuji tanpa ESP32.
- Jika laptop sedang terhubung ke WiFi SoftAP robot (`SBR-Kelompok`), kamu juga bisa menguji UI baru langsung ke ESP32 asli tanpa flash firmware terlebih dahulu lewat:
  `http://127.0.0.1:5500/?esp=192.168.4.1`

## Integrasi ke ESP32 (Saat Desain Sudah Final)

Jika tampilan baru sudah disetujui dan siap dipakai di firmware ESP32, gabungkan kembali `index.html` + `style.css` + `app.js` ke format header `PROGMEM` dengan:

```bash
python web-ui-dev/export_to_header.py
```

Secara default hasil ekspor ditulis ke `web-ui-dev/generated_web_ui.h` sehingga `include/web_ui.h` tetap aman.
