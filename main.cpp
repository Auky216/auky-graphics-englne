#include "config.h"
#include "color.h"
#include "framebuffer.h"
#include "renderer2D.h"

int main() {

    limpiarPantalla(Colores::NEGRO);

    pintarRectangulo(
        100, 100, 400, 400,
        Colores::ROJO
    );

    pintarRectanguloRelleno(
        600, 100, 900, 400,
        Colores::VERDE
    );

    pintarLinea(
        100, 500, 900, 800,
        Colores::AZUL
    );

    // Dos triangulos que comparten una arista, sin huecos ni doble cobertura.
    pintarTrianguloRelleno({100, 550}, {400, 550}, {400, 850}, Colores::CIAN);
    pintarTrianguloRelleno({100, 550}, {400, 850}, {100, 850}, Colores::MORADO);

    pintarTriangulo({500, 550}, {750, 850}, {950, 600}, Colores::AMARILLO);
    pintarTrianguloRelleno({-80, 420}, {160, 420}, {40, 650}, Colores::NARANJA);
    pintarPoligono({{450, 80}, {550, 50}, {620, 140}, {540, 240}, {440, 180}},
                   Colores::ROSADO);
    pintarLinea(-100, 950, 1100, 900, Colores::BLANCO);

    renderizar();

    return 0;
}
