#!/bin/bash

set -e
cd "$(dirname "$0")"

modo="--solido"
abrir=true
ambos=false
pruebas=false

for argumento in "$@"; do
    case "$argumento" in
        --solido|--alambre|--2d) modo="$argumento" ;;
        --sin-abrir) abrir=false ;;
        --ambos) ambos=true ;;
        --pruebas) pruebas=true ;;
        *) echo "Uso: bash run.sh [--solido|--alambre|--2d|--ambos|--pruebas] [--sin-abrir]" >&2; exit 1 ;;
    esac
done

if [ "$pruebas" = true ]; then
    g++ -std=c++17 -Wall -Wextra -O2 -Iinclude tests/*.cpp src/*.cpp -o /tmp/auky-pruebas
    /tmp/auky-pruebas
    exit 0
fi

g++ -std=c++17 -Wall -Wextra -O2 -Iinclude main.cpp src/*.cpp -o renderer

if [ "$ambos" = true ]; then
    ./renderer --solido > output_solido.ppm
    ./renderer --alambre > output_alambre.ppm
    imagenes=(output_solido.ppm output_alambre.ppm)
else
    ./renderer "$modo" > output.ppm
    imagenes=(output.ppm)
fi

echo "Render generado correctamente: ${imagenes[*]}"

# --sin-abrir permite generar la imagen en terminales sin visor grafico.
if [ "$abrir" = true ] && command -v open >/dev/null 2>&1; then
    open "${imagenes[@]}"
fi
