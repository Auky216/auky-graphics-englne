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

void pintarLineaHorizontal(int x1,int x2,int y){
    if (x1 >= ANCHO)
        throw "Fuera de Rango X1";
    if (x2 >= ANCHO)
        throw "Fuera de Rango X2";

    if (y >= LARGO)
        throw "Fuera de Rango Y";

    int indice;
    for(int i = x1; i < x2; i++){
        indice = y * ANCHO + i;
        pantalla[indice] = Color{255,0,0};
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

int main() {
    /*
    for (int i = 0; i < LARGO; i++) {
        pintarPixelRojo(i, i);
    }
    
    
    */
    pintarLineaHorizontal(200,1000,360);

    renderizar();

    return 0;
}