#include <algorithm>
#include <cassert>
#include <cmath>
#include <climits>
#include <iostream>
#include <limits>
#include <sstream>
#include <vector>

#include "config.h"
#include "framebuffer.h"
#include "renderer2D.h"
#include "math_utils.h"

using namespace std;

bool iguales(Color a, Color b) {
    return a.rojo == b.rojo && a.verde == b.verde && a.azul == b.azul;
}

bool cerca(double a, double b) {

    return abs(a - b) < 1e-10;
}

void comprobar(Vector2 vector, double x, double y) {
    assert(cerca(vector.x, x) && cerca(vector.y, y));
}

void comprobar(Vector3 vector, double x, double y, double z) {
    assert(cerca(vector.x, x) && cerca(vector.y, y) && cerca(vector.z, z));
}

vector<bool> capturar() {
    vector<bool> mascara;
    mascara.reserve(ANCHO * LARGO);
    for (int y = 0; y < LARGO; y++)
        for (int x = 0; x < ANCHO; x++)
            mascara.push_back(!iguales(obtenerPixel(x, y), Colores::NEGRO));
    return mascara;
}

void probarFramebuffer() {
    limpiarPantalla(Colores::VERDE);
    assert(dentroDePantalla(0, 0));
    assert(dentroDePantalla(ANCHO - 1, LARGO - 1));
    assert(!dentroDePantalla(-1, 0));
    assert(!dentroDePantalla(0, -1));
    assert(!dentroDePantalla(ANCHO, 0));
    assert(!dentroDePantalla(0, LARGO));
    for (Vector2 punto : vector<Vector2>{{-1, 0}, {0, -1}, {ANCHO, 0}, {0, LARGO}}) {
        pintarPixel(int(punto.x), int(punto.y), Colores::ROJO);
        assert(iguales(obtenerPixel(int(punto.x), int(punto.y)), Colores::NEGRO));
    }
    assert(iguales(obtenerPixel(0, 0), Colores::VERDE));
    pintarPixel(ANCHO - 1, LARGO - 1, Colores::AZUL);
    assert(iguales(obtenerPixel(ANCHO - 1, LARGO - 1), Colores::AZUL));
}

void probarLineas() {
    // Ocho direcciones, horizontal, vertical y punto; invertir extremos conserva pixeles.
    for (Vector2 extremo : vector<Vector2>{{70, 55}, {55, 70}, {45, 70}, {30, 55},
                                          {30, 45}, {45, 30}, {55, 30}, {70, 45},
                                          {70, 50}, {50, 70}, {50, 50}}) {
        limpiarPantalla(Colores::NEGRO);
        pintarLinea(50, 50, int(extremo.x), int(extremo.y), Colores::ROJO);
        auto mascara = capturar();
        assert(iguales(obtenerPixel(50, 50), Colores::ROJO));
        assert(iguales(obtenerPixel(int(extremo.x), int(extremo.y)), Colores::ROJO));
        int cantidad = 0;
        for (bool pintado : mascara) cantidad += pintado;
        assert(cantidad == int(max(abs(extremo.x - 50), abs(extremo.y - 50))) + 1);
        limpiarPantalla(Colores::NEGRO);
        pintarLinea(int(extremo.x), int(extremo.y), 50, 50, Colores::ROJO);
        assert(mascara == capturar());
    }
    limpiarPantalla(Colores::NEGRO);
    pintarLinea(INT_MIN, 20, INT_MAX, 20, Colores::BLANCO);
    pintarLinea(30, INT_MAX, 30, INT_MIN, Colores::VERDE);
    pintarLinea(-100, -100, 100, 100, Colores::ROJO);
    pintarLinea(-20, -10, -1, 100, Colores::AZUL);
    for (int x = 0; x < ANCHO; x++)
        if (x != 20 && x != 30) assert(iguales(obtenerPixel(x, 20), Colores::BLANCO));
    assert(iguales(obtenerPixel(0, 0), Colores::ROJO));
    assert(iguales(obtenerPixel(100, 100), Colores::ROJO));
    assert(iguales(obtenerPixel(30, LARGO - 1), Colores::VERDE));
    assert(iguales(obtenerPixel(0, 100), Colores::NEGRO));

    limpiarPantalla(Colores::NEGRO);
    pintarLineaHorizontal(INT_MAX, INT_MIN, 0, Colores::ROJO);
    pintarLineaVertical(0, INT_MAX, INT_MIN, Colores::VERDE);
    assert(iguales(obtenerPixel(ANCHO - 1, 0), Colores::ROJO));
    assert(iguales(obtenerPixel(0, LARGO - 1), Colores::VERDE));
    pintarRectanguloRelleno(5, 5, -5, -5, Colores::AZUL);
    assert(iguales(obtenerPixel(5, 5), Colores::AZUL));
    assert(iguales(obtenerPixel(6, 6), Colores::NEGRO));
    pintarRectangulo(-10, -10, 15, 15, Colores::CIAN);
    assert(iguales(obtenerPixel(0, 15), Colores::CIAN));
    assert(iguales(obtenerPixel(15, 0), Colores::CIAN));
}

void probarTriangulos() {
    Vector2 a = {-10, -10}, b = {50, 0}, c = {10, 60};
    limpiarPantalla(Colores::NEGRO);
    pintarTrianguloRelleno(a, b, c, Colores::ROJO);
    auto mascara = capturar();
    assert(iguales(obtenerPixel(10, 10), Colores::ROJO));
    limpiarPantalla(Colores::NEGRO);
    pintarTrianguloRelleno(a, c, b, Colores::ROJO);
    assert(mascara == capturar());

    limpiarPantalla(Colores::NEGRO);
    pintarTrianguloRelleno({0, 0}, {10, 10}, {20, 20}, Colores::ROJO);
    pintarTrianguloRelleno({10, 10}, {10, 10}, {10, 10}, Colores::ROJO);
    pintarTrianguloRelleno({-100, -100}, {-10, -100}, {-50, -20}, Colores::ROJO);
    pintarTrianguloRelleno({1e100, 1e100}, {2e100, 1e100}, {1e100, 2e100}, Colores::ROJO);
    double infinito = numeric_limits<double>::infinity();
    pintarTrianguloRelleno({infinito, 0}, b, c, Colores::ROJO);
    for (bool pintado : capturar()) assert(!pintado);

    // Cada muestra del cuadrado pertenece exactamente a uno de los triangulos.
    // Prueba las dos diagonales, ambas orientaciones y vertices fraccionarios.
    for (double desplazamiento : {0.0, 0.25}) {
        double inicio = 10 + desplazamiento, fin = 40 + desplazamiento;
        Vector2 p = {inicio, inicio}, q = {fin, inicio};
        Vector2 r = {fin, fin}, s = {inicio, fin};
        for (bool otraDiagonal : {false, true}) {
            for (bool invertir : {false, true}) {
                Vector2 primeroA = p, primeroB = q, primeroC = otraDiagonal ? s : r;
                Vector2 segundoA = otraDiagonal ? q : p, segundoB = r, segundoC = s;
                if (invertir) {
                    swap(primeroB, primeroC);
                    swap(segundoB, segundoC);
                }
                limpiarPantalla(Colores::NEGRO);
                pintarTrianguloRelleno(primeroA, primeroB, primeroC, Colores::ROJO);
                auto primera = capturar();
                limpiarPantalla(Colores::NEGRO);
                pintarTrianguloRelleno(segundoA, segundoB, segundoC, Colores::VERDE);
                auto segunda = capturar();
                for (int y = 0; y < LARGO; y++) {
                    for (int x = 0; x < ANCHO; x++) {
                        int indice = y * ANCHO + x;
                        int cobertura = int(primera[indice]) + int(segunda[indice]);
                        bool interior = x >= inicio && x < fin && y >= inicio && y < fin;
                        assert(cobertura == (interior ? 1 : 0));
                    }
                }
            }
        }
    }
    limpiarPantalla(Colores::NEGRO);
    pintarTriangulo({-10, 10}, {10, 10}, {10, 30}, Colores::AMARILLO);
    assert(iguales(obtenerPixel(0, 10), Colores::AMARILLO));
    pintarPoligono({}, Colores::ROJO);
    pintarPoligono({{80, 80}}, Colores::ROJO);
    pintarPoligono({{90, 90}, {95, 90}}, Colores::VERDE);
    pintarPoligono({{100, 100}, {120, 100}, {120, 120}, {100, 120}}, Colores::AZUL);
    assert(iguales(obtenerPixel(80, 80), Colores::ROJO));
    assert(iguales(obtenerPixel(93, 90), Colores::VERDE));
    assert(iguales(obtenerPixel(100, 110), Colores::AZUL));
}

void probarMatematicas() {
    Vector2 a = {3, 4}, b = {1, 2};
    comprobar(sumar(a, b), 4, 6);
    comprobar(restar(a, b), 2, 2);
    comprobar(multiplicar(a, 2), 6, 8);
    comprobar(dividir(a, 2), 1.5, 2);
    comprobar(dividir(a, 0), 0, 0);
    assert(cerca(magnitud(a), 5) && cerca(magnitudCuadrada(a), 25));
    comprobar(normalizar(a), 0.6, 0.8);
    comprobar(normalizar(Vector2{0, 0}), 0, 0);
    assert(cerca(distancia(a, b), sqrt(8.0)));
    assert(cerca(productoPunto(a, b), 11));
    assert(cerca(productoCruzado(a, b), 2));
    comprobar(interpolarLineal(a, b, 0.5), 2, 3);
    comprobar(interpolarLineal(a, b, 2), -1, 0);

    Vector3 c = {2, 3, 6}, d = {1, 1, 1};
    comprobar(sumar(c, d), 3, 4, 7);
    comprobar(restar(c, d), 1, 2, 5);
    comprobar(multiplicar(c, 2), 4, 6, 12);
    comprobar(dividir(c, 2), 1, 1.5, 3);
    comprobar(dividir(c, 0), 0, 0, 0);
    assert(cerca(magnitud(c), 7) && cerca(magnitudCuadrada(c), 49));
    comprobar(normalizar(c), 2.0 / 7, 3.0 / 7, 6.0 / 7);
    comprobar(normalizar(Vector3{0, 0, 0}), 0, 0, 0);
    assert(cerca(distancia(c, d), sqrt(30.0)));
    assert(cerca(productoPunto(c, d), 11));
    comprobar(productoCruzado(c, d), -3, 4, -1);
    assert(cerca(productoPunto(productoCruzado(c, d), c), 0));
    comprobar(interpolarLineal(c, d, 0), 2, 3, 6);
    comprobar(interpolarLineal(c, d, 1), 1, 1, 1);
    comprobar(interpolarLineal(c, d, 0.5), 1.5, 2, 3.5);

    Vector3 pesos;
    assert(calcularBaricentricas({1, 1}, {0, 0}, {4, 0}, {0, 4}, pesos));
    comprobar(pesos, 0.5, 0.25, 0.25);
    assert(calcularBaricentricas({1, 1}, {0, 0}, {0, 4}, {4, 0}, pesos));
    comprobar(pesos, 0.5, 0.25, 0.25);
    assert(calcularBaricentricas({8, 8}, {0, 0}, {4, 0}, {0, 4}, pesos));
    comprobar(pesos, -3, 2, 2);
    assert(!calcularBaricentricas({1, 1}, {0, 0}, {1, 1}, {2, 2}, pesos));
    comprobar(pesos, 0, 0, 0);
    assert(cerca(gradosARadianes(180), acos(-1.0)));
}

void probarPPM() {
    limpiarPantalla(Colores::ROSADO);
    ostringstream salida;
    streambuf* anterior = cout.rdbuf(salida.rdbuf());
    renderizar();
    cout.rdbuf(anterior);
    istringstream entrada(salida.str());
    string formato;
    int ancho, largo, maximo;
    entrada >> formato >> ancho >> largo >> maximo;
    assert(formato == "P3" && ancho == ANCHO && largo == LARGO && maximo == 255);
    for (int i = 0; i < ANCHO * LARGO; i++) {
        Color color;
        assert(bool(entrada >> color.rojo >> color.verde >> color.azul));
        assert(iguales(color, Colores::ROSADO));
    }
    string sobrante;
    assert(!(entrada >> sobrante));
}

// Pruebas adicionales de matrices, transformaciones y geometria 3D.
void probarFundamentos3D();
void probarPipeline3D();
void probarIluminacionSombras();


int main() {
    probarFramebuffer();
    probarLineas();
    probarTriangulos();
    probarMatematicas();
    probarPPM();
    probarFundamentos3D();
    probarPipeline3D();
    probarIluminacionSombras();
    cout << "Todas las pruebas pasaron.\n";
}
