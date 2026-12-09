#!/bin/bash

set -e

g++ -std=c++17 -Wall -Wextra -O2 -Iinclude main.cpp src/*.cpp -o renderer

./renderer > output.ppm

open output.ppm

ope

echo "Render generado correctamente"