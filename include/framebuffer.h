#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "color.h"
#include <iosfwd>

// O(1). La validacion se centraliza aqui.
bool dentroDePantalla(int x, int y);

// O(1). Ignora coordenadas fuera de pantalla.
void pintarPixel(int x, int y, Color color);

// O(1). Devuelve Colores::NEGRO para coordenadas invalidas.
Color obtenerPixel(int x, int y);

// O(ANCHO * LARGO).
void limpiarPantalla(Color color);

// O(ANCHO * LARGO). Escribe PPM P3 en la salida estandar.
void renderizar();
void renderizar(std::ostream& salida);

#endif
