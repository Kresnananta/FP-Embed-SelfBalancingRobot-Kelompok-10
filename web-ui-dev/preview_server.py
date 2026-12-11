"""
Local Preview Server untuk Pengembangan Web UI Self-Balancing Robot
===================================================================
Menjalankan HTTP server lokal ringan (pure Python stdlib, tanpa instalasi tambahan)
untuk folder `web-ui-dev/` dengan header anti-cache agar perubahan HTML/CSS/JS
langsung terlihat saat browser di-refresh (F5).

Cara pakai:
    python web-ui-dev/preview_server.py
    python web-ui-dev/preview_server.py --port 5500 --no-open
"""

import argparse
import functools
import os
import threading
import webbrowser
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

UI_DIR = os.path.dirname(os.path.abspath(__file__))


class NoCacheHandler(SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
        self.send_header("Pragma", "no-cache")
        self.send_header("Expires", "0")
        super().end_headers()


def main():
    parser = argparse.ArgumentParser(description="Local preview server untuk web-ui-dev/")
    parser.add_argument("--host", default="127.0.0.1", help="Host bind (default: 127.0.0.1)")
    parser.add_argument("--port", type=int, default=5500, help="Port HTTP (default: 5500)")
    parser.add_argument("--no-open", action="store_true", help="Jangan buka browser otomatis")
    args = parser.parse_args()

    handler = functools.partial(NoCacheHandler, directory=UI_DIR)
    server = ThreadingHTTPServer((args.host, args.port), handler)
    url = f"http://{args.host}:{args.port}/"

    print("=" * 64)
    print("  SBR Web UI — Local Preview Server")
    print("=" * 64)
    print(f"  Folder UI     : {UI_DIR}")
    print(f"  Preview URL   : {url}")
    print(f"  Live ESP32    : {url}?esp=192.168.4.1  (jika terhubung ke WiFi robot)")
    print("  Edit index.html / style.css / app.js lalu tekan F5 di browser.")
    print("  Tekan Ctrl+C untuk menghentikan server.")
    print("=" * 64)

    if not args.no_open:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nServer local preview dihentikan.")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
