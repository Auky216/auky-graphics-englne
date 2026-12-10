#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

#include "camera.h"
#include "clipping.h"
#include "projection.h"
#include "depthbuffer.h"
#include "renderer3D.h"
#include "framebuffer.h"
#include "config.h"
#include "geometry.h"
#include "transform.h"
#include "math_utils.h"

using namespace std;

namespace {

bool cercaPipeline(double a, double b) {

    return abs(a - b) < 1e-9;
}


void comprobarPunto(Vector3 a, Vector3 b) {

    assert(distancia(a, b) < 1e-9);
}


int codigoColor(Color color) {

    return color.rojo * 65536 + color.verde * 256 + color.azul;
}


vector<int> capturarImagen() {

    vector<int> imagen;
    imagen.reserve(ANCHO * LARGO);
    for (int y = 0; y < LARGO; y++) {
        for (int x = 0; x < ANCHO; x++) {
            imagen.push_back(codigoColor(obtenerPixel(x, y)));
        }
    }
    return imagen;
}


int contarPixeles() {

    int cantidad = 0;
    for (int y = 0; y < LARGO; y++) {
        for (int x = 0; x < ANCHO; x++) {
            cantidad += codigoColor(obtenerPixel(x, y)) != codigoColor(Colores::NEGRO);
        }
    }
    return cantidad;
}


void probarProyecciones() {

    Matrix4 perspectiva;
    assert(crearPerspectiva(gradosARadianes(90), 2, 1, 11, perspectiva));
    Vector3 normalizada = {9, 9, 9};
    double inversoW = 9;
    assert(dividirPerspectiva(multiplicar(perspectiva, Vector4{0, 0, 1, 1}), normalizada, inversoW));
    comprobarPunto(normalizada, {0, 0, 0});
    assert(cercaPipeline(inversoW, 1));
    assert(dividirPerspectiva(multiplicar(perspectiva, Vector4{22, 11, 11, 1}), normalizada, inversoW));
    comprobarPunto(normalizada, {1, 1, 1});
    assert(cercaPipeline(inversoW, 1.0 / 11));

    Matrix4 ortografica;
    assert(crearOrtografica(4, 2, 1, 11, ortografica));
    assert(dividirPerspectiva(multiplicar(ortografica, Vector4{-2, -1, 1, 1}), normalizada, inversoW));
    comprobarPunto(normalizada, {-1, -1, 0});
    assert(dividirPerspectiva(multiplicar(ortografica, Vector4{2, 1, 11, 1}), normalizada, inversoW));
    comprobarPunto(normalizada, {1, 1, 1});
    assert(inversoW == 1);

    Vector3 pantalla;
    assert(transformarViewport({-1, 1, 0}, pantalla));
    comprobarPunto(pantalla, {0, 0, 0});
    assert(transformarViewport({1, -1, 1}, pantalla));
    comprobarPunto(pantalla, {ANCHO - 1.0, LARGO - 1.0, 1});
    assert(transformarViewport({0, 0, 0.5}, pantalla));
    comprobarPunto(pantalla, {(ANCHO - 1) / 2.0, (LARGO - 1) / 2.0, 0.5});

    double infinito = numeric_limits<double>::infinity();
    double nan = numeric_limits<double>::quiet_NaN();
    Matrix4 original = identidad4();
    Matrix4 resultado = original;
    for (double fov : {0.0, -1.0, gradosARadianes(180), infinito, nan}) {
        assert(!crearPerspectiva(fov, 1, 1, 10, resultado));
        assert(aproximadamenteIguales(resultado, original));
    }
    for (double aspecto : {0.0, -1.0, infinito, nan}) {
        assert(!crearPerspectiva(1, aspecto, 1, 10, resultado));
        assert(!crearOrtografica(aspecto, 1, 1, 10, resultado));
        assert(!crearOrtografica(1, aspecto, 1, 10, resultado));
    }
    for (auto planos : vector<Vector2>{{0, 10}, {-1, 10}, {10, 10}, {11, 10}, {1, infinito}, {nan, 10}}) {
        assert(!crearPerspectiva(1, 1, planos.x, planos.y, resultado));
        assert(!crearOrtografica(2, 2, planos.x, planos.y, resultado));
    }
    normalizada = {9, 9, 9};
    inversoW = 9;
    assert(!dividirPerspectiva({0, 0, 0, 0}, normalizada, inversoW));
    assert(!dividirPerspectiva({0, 0, 0, -1}, normalizada, inversoW));
    assert(!dividirPerspectiva({infinito, 0, 0, 1}, normalizada, inversoW));
    comprobarPunto(normalizada, {9, 9, 9});
    assert(inversoW == 9);
    assert(!transformarViewport({nan, 0, 0}, pantalla));
    assert(esFinito(Vector4{1, 2, 3, 4}));
    assert(!esFinito(Vector4{1, 2, 3, infinito}));
    Vector4 interpolado = interpolarLineal(Vector4{0, 2, 4, 6}, Vector4{2, 4, 6, 8}, 0.5);
    assert(interpolado.x == 1 && interpolado.y == 3 && interpolado.z == 5 && interpolado.w == 7);
}


void probarCamara() {

    Camara camara;
    comprobarPunto(direccionFrontal(camara), {0, 0, 1});
    comprobarPunto(direccionDerecha(camara), {1, 0, 0});
    comprobarPunto(direccionArriba(camara), {0, 1, 0});
    Matrix4 vista;
    assert(crearVista(camara, vista));
    assert(aproximadamenteIguales(vista, identidad4()));
    camara.posicion = {2, 3, -5};
    assert(crearVista(camara, vista));
    comprobarPunto(transformarPunto(vista, camara.posicion), {0, 0, 0});
    comprobarPunto(transformarPunto(vista, {2, 3, -4}), {0, 0, 1});
    assert(rotarCamara(camara, gradosARadianes(90), 0));
    comprobarPunto(direccionFrontal(camara), {1, 0, 0});
    comprobarPunto(direccionDerecha(camara), {0, 0, -1});
    assert(moverCamara(camara, {2, 1, 3}));
    comprobarPunto(camara.posicion, {5, 4, -7});
    assert(crearVista(camara, vista));
    comprobarPunto(transformarPunto(vista, {6, 4, -7}), {0, 0, 1});
    assert(rotarCamara(camara, 0, gradosARadianes(30)));
    assert(cercaPipeline(productoPunto(direccionFrontal(camara), direccionArriba(camara)), 0));
    assert(cercaPipeline(magnitud(direccionFrontal(camara)), 1));
    assert(cercaPipeline(magnitud(direccionArriba(camara)), 1));
    assert(rotarCamara(camara, 0, 1000));
    assert(camara.anguloVertical < gradosARadianes(90));
    assert(crearVista(camara, vista));
    assert(rotarCamara(camara, 0, -2000));
    assert(camara.anguloVertical > -gradosARadianes(90));

    assert(crearLookAt({1, 2, 3}, {2, 2, 3}, {0, 1, 0}, vista));
    comprobarPunto(transformarPunto(vista, {2, 2, 3}), {0, 0, 1});
    Matrix4 anterior = vista;
    assert(!crearLookAt({0, 0, 0}, {0, 0, 0}, {0, 1, 0}, vista));
    assert(!crearLookAt({0, 0, 0}, {0, 0, 1}, {0, 0, 1}, vista));
    assert(aproximadamenteIguales(anterior, vista));
    double nan = numeric_limits<double>::quiet_NaN();
    Vector3 posicion = camara.posicion;
    assert(!moverCamara(camara, {nan, 0, 0}));
    comprobarPunto(camara.posicion, posicion);
    double angulo = camara.anguloHorizontal;
    assert(!rotarCamara(camara, nan, 0));
    assert(camara.anguloHorizontal == angulo);
    assert(configurarCamara(camara, 1, 0.5, 30));
    assert(!configurarCamara(camara, 0, 1, 10));
    assert(camara.fov == 1 && camara.cercano == 0.5 && camara.lejano == 30);
}


void comprobarInterior(const VerticeClip& vertice) {

    for (Vector4 plano : planosVision()) {
        assert(evaluarPlano(vertice.posicion, plano) >= -1e-12);
    }
}


void probarClipping() {

    VerticeClip centro = {{0, 0, 0.5, 1}, {0, 0, 0}};
    vector<Vector4> exteriores = {{-2, 0, 0.5, 1}, {2, 0, 0.5, 1},
                                  {0, -2, 0.5, 1}, {0, 2, 0.5, 1},
                                  {0, 0, -0.5, 1}, {0, 0, 1.5, 1}};
    for (size_t i = 0; i < exteriores.size(); i++) {
        VerticeClip a = centro, b = {exteriores[i], {2, 4, 6}};
        assert(evaluarPlano(b.posicion, planosVision()[i]) < 0);
        VerticeClip interseccion;
        assert(intersectarPlano(a, b, planosVision()[i], interseccion));
        assert(cercaPipeline(evaluarPlano(interseccion.posicion, planosVision()[i]), 0));
        comprobarPunto(interseccion.atributo, {1, 2, 3});
        assert(recortarSegmento(a, b));
        comprobarInterior(a);
        comprobarInterior(b);
        comprobarPunto(b.atributo, {1, 2, 3});
        VerticeClip invertidoA = {exteriores[i], {2, 4, 6}}, invertidoB = centro;
        assert(recortarSegmento(invertidoA, invertidoB));
        assert(invertidoA.posicion.x == b.posicion.x && invertidoA.posicion.y == b.posicion.y
            && invertidoA.posicion.z == b.posicion.z && invertidoA.posicion.w == b.posicion.w);
        auto poligono = recortarTriangulo({exteriores[i], {}}, {{-0.2, -0.2, 0.3, 1}, {}},
                                         {{0.2, 0.2, 0.7, 1}, {}});
        assert(poligono.size() >= 3);
        for (const auto& vertice : poligono)
            comprobarInterior(vertice);
    }
    VerticeClip atributoHomogeneo;
    assert(intersectarPlano({{0, 0, -1, 1}, {0, 0, 0}}, {{2, 0, 1, 3}, {2, 4, 6}},
                            planosVision()[4], atributoHomogeneo));
    assert(atributoHomogeneo.posicion.x == 1 && atributoHomogeneo.posicion.w == 2);
    comprobarPunto(atributoHomogeneo.atributo, {1, 2, 3});
    VerticeClip a = {{-2, 0, 0.5, 1}, {}}, b = {{-3, 0, 0.5, 1}, {}};
    assert(!recortarSegmento(a, b));
    assert(a.posicion.x == -2 && b.posicion.x == -3);
    assert(!intersectarPlano(centro, centro, planosVision()[0], a));
    assert(a.posicion.x == -2);
    a = {{0, 0, -2, -1}, {}}, b = {{1, 0, -2, -1}, {}};
    assert(!recortarSegmento(a, b));
    assert(recortarTriangulo(a, b, {{0, 1, -2, -1}, {}}).empty());
    double nan = numeric_limits<double>::quiet_NaN();
    assert(recortarTriangulo(centro, centro, {{nan, 0, 0, 1}, {}}).empty());
    // Entradas sobre el near plane no deben duplicar vertices al recortar.
    auto sobrePlano = recortarTriangulo({{-0.5, 0, 0, 1}, {}}, {{0.5, 0, 0, 1}, {}},
                                       {{0, 0.5, -1, 1}, {}});
    assert(sobrePlano.empty());
}


void probarDepthBuffer() {

    iniciarFotograma(Colores::ROJO);
    assert(isinf(obtenerProfundidad(0, 0)));
    assert(isinf(obtenerProfundidad(-1, 0)));
    for (Vector2 punto : vector<Vector2>{{-1, 0}, {0, -1}, {ANCHO, 0}, {0, LARGO}})
        assert(!probarProfundidad(int(punto.x), int(punto.y), 0.5));
    assert(probarProfundidad(0, 0, 1));
    assert(probarProfundidad(0, 0, 0.5));
    assert(!probarProfundidad(0, 0, 0.5));
    assert(!probarProfundidad(0, 0, 0.7));
    assert(!probarProfundidad(0, 0, -0.1));
    assert(!probarProfundidad(0, 0, 1.1));
    assert(!probarProfundidad(0, 0, numeric_limits<double>::quiet_NaN()));
    assert(probarProfundidad(ANCHO - 1, LARGO - 1, 0));
    iniciarFotograma(Colores::NEGRO);
    assert(isinf(obtenerProfundidad(0, 0)));
    assert(isinf(obtenerProfundidad(ANCHO - 1, LARGO - 1)));
    assert(codigoColor(obtenerPixel(0, 0)) == codigoColor(Colores::NEGRO));
}


Malla crearTrianguloPrueba(double profundidad) {

    // Triangulo frontal en coordenadas NDC para proyeccion identidad.
    return {{{{-0.8, -0.8, profundidad}}, {{0, 0.8, profundidad}}, {{0.8, -0.8, profundidad}}},
            {{{0, 1, 2}}}};
}


void probarRasterizacion3D() {

    Matrix4 identidad = identidad4();
    Malla cercano = crearTrianguloPrueba(0.2);
    Malla lejano = crearTrianguloPrueba(0.8);
    iniciarFotograma();
    renderizarMalla(lejano, identidad, identidad, identidad, Colores::AZUL);
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::ROJO);
    assert(codigoColor(obtenerPixel(500, 500)) == codigoColor(Colores::ROJO));
    assert(cercaPipeline(obtenerProfundidad(500, 500), 0.2));
    auto referencia = capturarImagen();
    iniciarFotograma();
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::ROJO);
    renderizarMalla(lejano, identidad, identidad, identidad, Colores::AZUL);
    assert(referencia == capturarImagen());

    // Profundidad exactamente igual: desempate RGB independiente del orden.
    iniciarFotograma();
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::ROJO);
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::VERDE);
    referencia = capturarImagen();
    iniciarFotograma();
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::VERDE);
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::ROJO);
    assert(referencia == capturarImagen());

    Malla invertido = cercano;
    swap(invertido.triangulos[0].indices[1], invertido.triangulos[0].indices[2]);
    iniciarFotograma();
    renderizarMalla(invertido, identidad, identidad, identidad, Colores::ROJO);
    assert(contarPixeles() == 0);
    ConfiguracionRender3D configuracion;
    configuracion.descartarCaras = false;
    renderizarMalla(invertido, identidad, identidad, identidad, Colores::ROJO, configuracion);
    assert(contarPixeles() > 0);

    iniciarFotograma();
    Malla degenerado = {{{{0, 0, 0.5}}, {{0.2, 0.2, 0.5}}, {{0.4, 0.4, 0.5}}}, {{{0, 1, 2}}}};
    renderizarMalla(degenerado, identidad, identidad, identidad, Colores::ROJO);
    Malla indiceInvalido = cercano;
    indiceInvalido.triangulos[0].indices[0] = 500;
    renderizarMalla(indiceInvalido, identidad, identidad, identidad, Colores::ROJO);
    assert(contarPixeles() == 0);

    // Recorte de un triangulo contra near; dos triangulos nuevos, sin perder cobertura.
    Malla parcial = crearTrianguloPrueba(0.5);
    parcial.vertices[0].posicion.z = -0.5;
    renderizarMalla(parcial, identidad, identidad, identidad, Colores::CIAN);
    assert(contarPixeles() > 0);
    assert(isinf(obtenerProfundidad(150, 850)));
    iniciarFotograma();
    Malla exterior = crearTrianguloPrueba(0.5);
    exterior.vertices[0].posicion.x = -3;
    renderizarMalla(exterior, identidad, identidad, identidad, Colores::CIAN);
    assert(contarPixeles() > 0);
    assert(isfinite(obtenerProfundidad(0, 700)));

    // Triangulo de profundidad variable: en su centroide los tres pesos son 1/3.
    Matrix4 perspectiva;
    assert(crearPerspectiva(gradosARadianes(90), 1, 1, 9, perspectiva));
    Malla variable;
    for (Vector3 pantalla : vector<Vector3>{{200, 200, 2}, {800, 200, 4}, {500, 800, 8}}) {
        double x = (2 * pantalla.x / (ANCHO - 1) - 1) * pantalla.z;
        double y = (1 - 2 * pantalla.y / (LARGO - 1)) * pantalla.z;
        variable.vertices.push_back({{x, y, pantalla.z}});
    }
    variable.triangulos.push_back({{0, 1, 2}});
    iniciarFotograma();
    renderizarMalla(variable, identidad, identidad, perspectiva, Colores::NARANJA);
    assert(cercaPipeline(obtenerProfundidad(500, 400), 0.796875));
    // Una cara plana a z NDC=0.75 gana en ese pixel aunque se dibuje primero.
    renderizarMalla(crearTrianguloPrueba(0.75), identidad, identidad, identidad, Colores::AZUL);
    assert(codigoColor(obtenerPixel(500, 400)) == codigoColor(Colores::AZUL));
    referencia = capturarImagen();
    iniciarFotograma();
    renderizarMalla(crearTrianguloPrueba(0.75), identidad, identidad, identidad, Colores::AZUL);
    renderizarMalla(variable, identidad, identidad, perspectiva, Colores::NARANJA);
    assert(referencia == capturarImagen());

    iniciarFotograma();
    renderizarMalla(generarCubo(1), matrizTraslacion({0, 0, -3}), identidad, perspectiva, Colores::ROJO);
    assert(contarPixeles() == 0);

    configuracion.modoAlambre = true;
    renderizarMalla(cercano, identidad, identidad, identidad, Colores::VERDE, configuracion);
    int pixelesAlambre = contarPixeles();
    assert(pixelesAlambre > 0 && pixelesAlambre < 4000);
    assert(isinf(obtenerProfundidad(500, 500)));

    iniciarFotograma();
    renderizarSegmento({-2, 0, 2}, {8, 0, 8}, identidad, identidad, perspectiva, Colores::BLANCO);
    double profundidadEsperada = 0.5625 + (0.984375 - 0.5625) * 500 / 999.0;
    assert(cercaPipeline(obtenerProfundidad(500, 500), profundidadEsperada));
    iniciarFotograma();
    renderizarSegmento({0, 0, -2}, {0, 0, -1}, identidad, identidad, perspectiva, Colores::ROJO);
    assert(contarPixeles() == 0);
    renderizarSegmento({0, 0, -1}, {0, 0, 3}, identidad, identidad, perspectiva, Colores::ROJO);
    assert(contarPixeles() == 1);
    assert(cercaPipeline(obtenerProfundidad(500, 500), 0));

    // Dos triangulos comparten una diagonal y se recortan contra los cuatro lados.
    // Cada muestra pertenece a uno solo, incluso despues de generar vertices nuevos.
    Malla mitadA = {{{{-2, -2, 0.5}}, {{-2, 2, 0.5}}, {{2, 2, 0.5}}}, {{{0, 1, 2}}}};
    Malla mitadB = {{{{-2, -2, 0.5}}, {{2, 2, 0.5}}, {{2, -2, 0.5}}}, {{{0, 1, 2}}}};
    iniciarFotograma();
    renderizarMalla(mitadA, identidad, identidad, identidad, Colores::ROJO);
    referencia = capturarImagen();
    iniciarFotograma();
    renderizarMalla(mitadB, identidad, identidad, identidad, Colores::VERDE);
    for (int y = 0; y < LARGO; y++) {
        for (int x = 0; x < ANCHO; x++) {
            int cobertura = (referencia[y * ANCHO + x] != 0) + (codigoColor(obtenerPixel(x, y)) != 0);
            assert(cobertura == ((x < ANCHO - 1 && y < LARGO - 1) ? 1 : 0));
        }
    }

    Matrix4 ortografica;
    assert(crearOrtografica(4, 4, 1, 9, ortografica));
    iniciarFotograma();
    renderizarMalla(generarCubo(1), matrizTraslacion({0, 0, 3}), identidad, ortografica, Colores::CIAN);
    assert(codigoColor(obtenerPixel(500, 500)) == codigoColor(Colores::CIAN));
    assert(cercaPipeline(obtenerProfundidad(500, 500), (2.5 - 1) / 8));

}

}


void probarPipeline3D() {

    probarProyecciones();
    probarCamara();
    probarClipping();
    probarDepthBuffer();
    probarRasterizacion3D();
}
