#include <cmath>
#include <algorithm>

#include "renderer2D.h"
#include "framebuffer.h"

using namespace std;

void pintarLineaHorizontal(
    int x1, int x2, int y, Color color
) {

    if (x1 > x2)
        swap(x1, x2);

    for (int x = x1; x <= x2; x++) {
        pintarPixel(x, y, color);
    }
}


void pintarLineaVertical(
    int x, int y1, int y2, Color color
) {

    if (y1 > y2)
        swap(y1, y2);

    for (int y = y1; y <= y2; y++) {
        pintarPixel(x, y, color);
    }
}


void pintarRectangulo(
    int x1, int y1,
    int x2, int y2,
    Color color
) {

    pintarLineaHorizontal(x1, x2, y1, color);
    pintarLineaHorizontal(x1, x2, y2, color);

    pintarLineaVertical(x1, y1, y2, color);
    pintarLineaVertical(x2, y1, y2, color);
}


void pintarRectanguloRelleno(
    int x1, int y1,
    int x2, int y2,
    Color color
) {

    if (x1 > x2)
        swap(x1, x2);

    if (y1 > y2)
        swap(y1, y2);

    for (int y = y1; y <= y2; y++) {

        for (int x = x1; x <= x2; x++) {

            pintarPixel(x, y, color);

        }
    }
}


// Algoritmo DDA
void pintarLinea(
    int x1, int y1,
    int x2, int y2,
    Color color
) {

    int deltaX = x2 - x1;
    int deltaY = y2 - y1;

    int numeroPasos = max(
        abs(deltaX),
        abs(deltaY)
    );

    if (numeroPasos == 0) {

        pintarPixel(x1, y1, color);
        return;
    }

    double incrementoX = double(deltaX) / numeroPasos;
    double incrementoY = double(deltaY) / numeroPasos;

    double x = x1;
    double y = y1;

    for (int i = 0; i <= numeroPasos; i++) {

        pintarPixel(
            int(round(x)),
            int(round(y)),
            color
        );

        x += incrementoX;
        y += incrementoY;
    }
}