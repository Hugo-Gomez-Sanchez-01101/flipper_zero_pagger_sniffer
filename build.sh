#!/usr/bin/env bash
#
# Compila (y opcionalmente instala) Pagger Sniffer usando ufbt.
#
#   ./build.sh            -> solo compila (dist/pagger_sniffer.fap)
#   ./build.sh install    -> compila, instala por USB y lanza en el Flipper
#
set -euo pipefail

cd "$(dirname "$0")"

if ! command -v ufbt >/dev/null 2>&1; then
    echo "error: 'ufbt' no esta instalado o no esta en el PATH." >&2
    echo "Instalalo con:  python -m pip install --upgrade ufbt" >&2
    exit 1
fi

case "${1:-build}" in
    build)
        echo ">> Compilando Pagger Sniffer..."
        ufbt
        echo ">> Listo: dist/pagger_sniffer.fap"
        ;;
    install|launch)
        echo ">> Compilando, instalando y lanzando en el Flipper (USB)..."
        ufbt launch
        ;;
    *)
        echo "uso: $0 [build|install]" >&2
        exit 2
        ;;
esac
