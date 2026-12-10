#!/bin/bash

set -e
cd "$(dirname "$0")"

if [ "${1:-}" = "--pruebas" ]; then
    g++ -std=c++17 -Wall -Wextra -O2 -Iinclude tests/pruebas.cpp src/*.cpp -o /tmp/auky-pruebas
    /tmp/auky-pruebas
    exit 0
fi

g++ -std=c++17 -Wall -Wextra -O2 -Iinclude main.cpp src/*.cpp -o renderer
./renderer > output.ppm

echo "Render generado correctamente: output.ppm"

# --sin-abrir permite generar la imagen en terminales sin visor grafico.
if [ "${1:-}" != "--sin-abrir" ] && command -v open >/dev/null 2>&1; then
    open output.ppm
fi
