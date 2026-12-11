"""
Bundle `web-ui-dev/` (index.html + style.css + app.js) menjadi header C++ PROGMEM
untuk ESP32 tanpa menimpa `include/web_ui.h` secara default.

Cara pakai (saat UI baru sudah final dan siap diuji di ESP32):
    python web-ui-dev/export_to_header.py
    python web-ui-dev/export_to_header.py --output web-ui-dev/generated_web_ui.h
"""

import argparse
import os
import re

UI_DIR = os.path.dirname(os.path.abspath(__file__))


def bundle_html(ui_dir: str) -> str:
    html_path = os.path.join(ui_dir, "index.html")
    css_path = os.path.join(ui_dir, "style.css")
    js_path = os.path.join(ui_dir, "app.js")

    with open(html_path, "r", encoding="utf-8") as f:
        html = f.read()
    with open(css_path, "r", encoding="utf-8") as f:
        css = f.read().strip()
    with open(js_path, "r", encoding="utf-8") as f:
        js = f.read().strip()

    css_pattern = r'<link\s+rel=["\']stylesheet["\']\s+href=["\']\.?/?style\.css["\']\s*/?>'
    js_pattern = r'<script\s+src=["\']\.?/?app\.js["\']\s*>\s*</script>'

    if not re.search(css_pattern, html):
        raise RuntimeError("Tag <link rel=\"stylesheet\" href=\"./style.css\"> tidak ditemukan di index.html")
    if not re.search(js_pattern, html):
        raise RuntimeError("Tag <script src=\"./app.js\"></script> tidak ditemukan di index.html")

    bundled = re.sub(css_pattern, lambda _: f"<style>\n{css}\n</style>", html, count=1)
    bundled = re.sub(js_pattern, lambda _: f"<script>\n{js}\n</script>", bundled, count=1)

    if ')rawliteral"' in bundled:
        raise RuntimeError('Konten HTML/CSS/JS mengandung substring terlarang `)rawliteral"`')

    return bundled.strip()


def build_header(html_content: str) -> str:
    return (
        "#pragma once\n"
        "#include <pgmspace.h>\n\n"
        "// Dihasilkan otomatis dari web-ui-dev/ (index.html + style.css + app.js)\n"
        "// Disajikan langsung dari Flash ESP32 (PROGMEM) di http://192.168.4.1\n"
        'static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(\n'
        f"{html_content}\n"
        ')rawliteral";\n'
    )


def main():
    parser = argparse.ArgumentParser(description="Export web-ui-dev/ ke header C++ PROGMEM")
    parser.add_argument(
        "--output",
        default=os.path.join(UI_DIR, "generated_web_ui.h"),
        help="File output header (default: web-ui-dev/generated_web_ui.h)",
    )
    args = parser.parse_args()

    bundled = bundle_html(UI_DIR)
    header = build_header(bundled)

    out_path = os.path.abspath(args.output)
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(header)

    print(f"Berhasil mengekspor header ESP32 ke: {out_path} ({len(header):,} byte)")


if __name__ == "__main__":
    main()
