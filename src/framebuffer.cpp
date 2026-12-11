#include <iostream>
#include <vector>

#include "config.h"
#include "framebuffer.h"

using namespace std;

static vector<Color> pantalla(
    ANCHO * LARGO, Colores::NEGRO
);

bool dentroDePantalla(int x, int y) {

    return coordenadasValidas(x, y, ANCHO, LARGO);
}

void pintarPixel(int x, int y, Color color) {

    if (!dentroDePantalla(x, y))
        return;

    int indice = y * ANCHO + x;
    pantalla[indice] = color;
}

Color obtenerPixel(int x, int y) {

    if (!dentroDePantalla(x, y))
        return Colores::NEGRO;

    return pantalla[y * ANCHO + x];
}

void limpiarPantalla(Color color) {

    for (int i = 0; i < ANCHO * LARGO; i++) {
        pantalla[i] = color;
    }
}

void renderizar(ostream& salida) {

    salida << "P3\n";
    salida << ANCHO << " " << LARGO << "\n";
    salida << "255\n";

    for (int i = 0; i < ANCHO * LARGO; i++) {

        salida << pantalla[i].rojo << " "
             << pantalla[i].verde << " "
             << pantalla[i].azul << "\n";
    }
}


void renderizar() {

    renderizar(cout);
}
