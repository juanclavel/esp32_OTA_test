#!/usr/bin/env bash
# Compila launcher/ChallengeArena.exe (Windows 64 bits) desde Linux, macOS o Windows (Git Bash).
# Requiere Go 1.24+. Para el icono: go install github.com/akavel/rsrc@latest
# Ejecutar otra vez cada vez que cambie web/challenge_arena.html.
set -euo pipefail
cd "$(dirname "$0")/../launcher"
cp ../web/challenge_arena.html .
if command -v rsrc >/dev/null; then
  rsrc -arch amd64 -ico icon.ico -manifest ChallengeArena.manifest -o rsrc_windows_amd64.syso
fi
GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags "-s -w" -o ChallengeArena.exe .
echo "Listo: $(pwd)/ChallengeArena.exe"
