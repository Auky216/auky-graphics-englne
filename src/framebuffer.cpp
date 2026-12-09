#include <iostream>
#include <vector>

#include "config.h"
#include "framebuffer.h"

using namespace std;

static vector<Color> pantalla(
    ANCHO * LARGO, Color{0, 0, 0}
);

void pintarPixel(int x, int y, Color color) {

    if (x < 0 || x >= ANCHO)
        return;

    if (y < 0 || y >= LARGO)
        return;

    int indice = y * ANCHO + x;

    pantalla[indice] = color;
}

void pintarPixelRojo(int x, int y) {

    pintarPixel(x, y, Color{255, 0, 0});
}

void limpiarPantalla(Color color) {

    for (int i = 0; i < ANCHO * LARGO; i++) {
        pantalla[i] = color;
    }
}

void renderizar() {

    cout << "P3\n";
    cout << ANCHO << " " << LARGO << "\n";
    cout << "255\n";

    for (int i = 0; i < ANCHO * LARGO; i++) {

        cout << pantalla[i].rojo << " "
             << pantalla[i].verde << " "
             << pantalla[i].azul << "\n";
    }
}