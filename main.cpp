#include "config.h"
#include "type.h"
#include "framebuffer.h"
#include "renderer2D.h"

int main() {

    limpiarPantalla(Color{0, 0, 0});

    pintarRectangulo(
        100, 100, 400, 400,
        Color{255, 0, 0}
    );

    pintarRectanguloRelleno(
        600, 100, 900, 400,
        Color{0, 255, 0}
    );

    pintarLinea(
        100, 500, 900, 800,
        Color{0, 100, 255}
    );

    renderizar();

    return 0;
}