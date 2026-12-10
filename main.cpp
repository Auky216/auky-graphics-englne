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

    renderizar();

    return 0;
}
