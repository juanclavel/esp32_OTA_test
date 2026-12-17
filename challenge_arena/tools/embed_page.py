#!/usr/bin/env python3
"""Comprime web/challenge_arena.html y lo guarda como buzzer_esp32s3/page_gz.h.

Ejecútalo cada vez que cambies la página, antes de compilar el firmware:
    python3 tools/embed_page.py
"""
import gzip
from pathlib import Path

root = Path(__file__).resolve().parent.parent
src = root / "web" / "challenge_arena.html"
dst = root / "buzzer_esp32s3" / "page_gz.h"

data = gzip.compress(src.read_bytes(), compresslevel=9, mtime=0)
lines = []
for i in range(0, len(data), 20):
    lines.append("  " + ", ".join(f"0x{b:02x}" for b in data[i:i + 20]) + ",")

dst.write_text(
    "// Generado por tools/embed_page.py a partir de web/challenge_arena.html. No editar a mano.\n"
    "#pragma once\n#include <Arduino.h>\n\n"
    f"const size_t PAGE_GZ_LEN = {len(data)};\n"
    "const uint8_t PAGE_GZ[] PROGMEM = {\n" + "\n".join(lines) + "\n};\n",
    encoding="utf-8",
)
print(f"{src.name}: {src.stat().st_size} bytes -> {dst.name}: {len(data)} bytes comprimidos")
