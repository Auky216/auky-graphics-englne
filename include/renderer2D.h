#ifndef RENDERER2D_H
#define RENDERER2D_H

#include "color.h"

void pintarLineaHorizontal(int x1, int x2, int y, Color color);

void pintarLineaVertical(int x, int y1, int y2, Color color);

void pintarRectangulo(int x1, int y1, int x2, int y2, Color color);

void pintarRectanguloRelleno(int x1, int y1, int x2, int y2, Color color);

void pintarLinea(int x1, int y1, int x2, int y2, Color color);

#endif
