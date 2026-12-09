#include <iostream>
#include <vector>

using namespace std;

const int ANCHO = 1280;
const int LARGO = 720;

struct Color {
    int rojo;
    int verde;
    int azul;
};

vector<Color> pantalla(ANCHO * LARGO, Color{0, 0, 0});

void pintarPixelRojo(int x,int y){
    if (x >= ANCHO)
        throw "Fuera de Rango X";
    if (y >= LARGO)
        throw "Fuera de Rango Y";

    int indice = y * ANCHO + x;
    pantalla[indice] = Color{255,0,0};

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

int main() {

    for (int i = 0; i < LARGO; i++) {
        pintarPixelRojo(i, i);
    }

    renderizar();

    return 0;
}