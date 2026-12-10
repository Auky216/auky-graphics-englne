#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "color.h"

void pintarPixel(int x, int y, Color color);

void pintarPixelRojo(int x, int y);

void limpiarPantalla(Color color);

void renderizar();

#endif
