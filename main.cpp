#include <iostream>
#include <vector>
#include <string>

#include "config.h"
#include "color.h"
#include "framebuffer.h"
#include "renderer2D.h"
#include "geometry.h"
#include "transform.h"
#include "math_utils.h"
#include "camera.h"
#include "projection.h"
#include "renderer3D.h"

// Ejemplo anterior de rasterizacion 2D.
void pintarEjemplo2D() {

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

}


// Escena 3D: suelo, cubo, esfera y piramide a distintas profundidades.
bool pintarEjemplo3D(bool modoAlambre) {

    Camara camara;
    camara.posicion = {0, 3, -7};
    rotarCamara(camara, gradosARadianes(2), gradosARadianes(-13));
    Matrix4 vista, proyeccion;
    if (!crearVista(camara, vista)
        || !crearPerspectiva(camara.fov, double(ANCHO) / LARGO, camara.cercano, camara.lejano, proyeccion)) {
        std::cerr << "Configuracion de camara o proyeccion invalida.\n";
        return false;
    }

    ConfiguracionRender3D configuracion;
    configuracion.modoAlambre = modoAlambre;
    // Alambre muestra tambien las caras posteriores; solido descarta sus caras.
    configuracion.descartarCaras = !modoAlambre;
    iniciarFotograma(Colores::NEGRO);

    Transformacion suelo;
    suelo.posicion = {0, -1, 5};
    renderizarMalla(generarPlano(16, 22), componerTransformacion(suelo), vista, proyeccion,
                   Colores::GRIS, configuracion);

    Transformacion cubo;
    cubo.posicion = {-2.4, 0, 2};
    cubo.rotacion = {gradosARadianes(10), gradosARadianes(30), gradosARadianes(5)};
    cubo.escala = {0.8, 0.8, 0.8};
    renderizarMalla(generarCubo(2), componerTransformacion(cubo), vista, proyeccion,
                   Colores::CIAN, configuracion);

    Transformacion esfera;
    esfera.posicion = {0, 0.2, 4.2};
    renderizarMalla(generarEsfera(1.2), componerTransformacion(esfera), vista, proyeccion,
                   Colores::NARANJA, configuracion);

    Transformacion piramide;
    piramide.posicion = {2.7, -1, 6};
    piramide.rotacion.y = gradosARadianes(-20);
    renderizarMalla(generarPiramide(2.5, 2.5, 3), componerTransformacion(piramide), vista, proyeccion,
                   Colores::MAGENTA, configuracion);
    return true;
}


int main(int cantidadArgumentos, char* argumentos[]) {

    bool modoAlambre = false;
    if (cantidadArgumentos > 2 || (cantidadArgumentos == 2 && std::string(argumentos[1]) != "--alambre"
        && std::string(argumentos[1]) != "--solido" && std::string(argumentos[1]) != "--2d")) {
        std::cerr << "Uso: ./renderer [--solido|--alambre|--2d]\n";
        return 1;
    }
    if (cantidadArgumentos == 2)
        modoAlambre = std::string(argumentos[1]) == "--alambre";

    // Para recuperar las figuras 2D, ejecutar ./renderer --2d.
    if (cantidadArgumentos == 2 && std::string(argumentos[1]) == "--2d")
        pintarEjemplo2D();
    else if (!pintarEjemplo3D(modoAlambre))
        return 1;

    renderizar();
    return 0;
}
