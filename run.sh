#!/bin/bash

set -e
cd "$(dirname "$0")"

abrir=true
ambos=false
pruebas=false
lote=false
argumentos=()
for argumento in "$@"; do
    case "$argumento" in
        --sin-abrir) abrir=false ;;
        --ambos) ambos=true ;;
        --pruebas) pruebas=true ;;
        --comparativas|--benchmark) lote=true; argumentos+=("$argumento") ;;
        *) argumentos+=("$argumento") ;;
    esac
done

# Recompilar solo cuando cambia una fuente, cabecera o este script.
compilar=false
if [ ! -x renderer ]; then compilar=true; fi
for fuente in main.cpp include/*.h src/*.cpp run.sh; do
    if [ "$fuente" -nt renderer ]; then compilar=true; fi
done

if [ "$pruebas" = true ]; then
    binario=/tmp/auky-pruebas
    recompilar=false
    if [ ! -x "$binario" ]; then recompilar=true; fi
    for fuente in tests/*.cpp include/*.h src/*.cpp run.sh; do
        if [ "$fuente" -nt "$binario" ]; then recompilar=true; fi
    done
    if [ "$recompilar" = true ]; then
        g++ -std=c++17 -Wall -Wextra -O2 -Iinclude tests/*.cpp src/*.cpp -o "$binario"
    fi
    "$binario"
    exit 0
fi

if [ "$compilar" = true ]; then
    g++ -std=c++17 -Wall -Wextra -O2 -Iinclude main.cpp src/*.cpp -o renderer
fi

if [ "$lote" = true ]; then
    ./renderer "${argumentos[@]}"
    echo "Resultados en renders/fase4"
    exit 0
fi

if [ "$ambos" = true ]; then
    ./renderer --solido "${argumentos[@]}" > output_solido.ppm
    ./renderer --alambre "${argumentos[@]}" > output_alambre.ppm
    imagenes=(output_solido.ppm output_alambre.ppm)
else
    ./renderer "${argumentos[@]}" > output.ppm
    imagenes=(output.ppm)
fi

echo "Render generado correctamente: ${imagenes[*]}"

# --sin-abrir permite generar la imagen en terminales sin visor grafico.
if [ "$abrir" = true ] && command -v open >/dev/null 2>&1; then
    open "${imagenes[@]}"
fi
