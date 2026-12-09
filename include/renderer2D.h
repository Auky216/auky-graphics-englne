#ifndef RENDERER2D_H
#define RENDERER2D_H

#include "type.h"

void pintarLineaHorizontal(
    int x1, int x2, int y,
    Color color = {255, 0, 0}
);

void pintarLineaVertical(
    int x, int y1, int y2,
    Color color = {255, 0, 0}
);

void pintarRectangulo(
    int x1, int y1, int x2, int y2,
    Color color = {255, 0, 0}
);

void pintarRectanguloRelleno(
    int x1, int y1, int x2, int y2,
    Color color = {255, 0, 0}
);

void pintarLinea(
    int x1, int y1, int x2, int y2,
    Color color = {255, 0, 0}
);

#endif