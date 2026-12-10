#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <map>
#include <utility>

#include "matrix.h"
#include "transform.h"
#include "geometry.h"
#include "math_utils.h"

using namespace std;

namespace {

void comprobarVector(Vector3 vector, Vector3 esperado) {

    assert(distancia(vector, esperado) < 1e-9);
}


void comprobarVector(Vector4 vector, Vector4 esperado) {

    assert(abs(vector.x - esperado.x) < 1e-9);
    assert(abs(vector.y - esperado.y) < 1e-9);
    assert(abs(vector.z - esperado.z) < 1e-9);
    assert(abs(vector.w - esperado.w) < 1e-9);
}


void probarMatrices3() {

    Matrix3 a = {{{1, 2, 3}, {0, 1, 4}, {5, 6, 0}}};
    Matrix3 b = {{{-2, 1, 0}, {3, 0, 1}, {4, -1, 2}}};
    Matrix3 producto = {{{16, -2, 8}, {19, -4, 9}, {8, 5, 6}}};
    Matrix3 inversaEsperada = {{{-24, 18, 5}, {20, -15, -4}, {-5, 4, 1}}};
    Matrix3 transpuesta = {{{1, 0, 5}, {2, 1, 6}, {3, 4, 0}}};
    Matrix3 identidad = identidad3();
    assert(aproximadamenteIguales(multiplicar(a, identidad), a));
    assert(aproximadamenteIguales(multiplicar(identidad, a), a));
    assert(aproximadamenteIguales(multiplicar(a, b), producto));
    assert(!aproximadamenteIguales(multiplicar(b, a), producto));
    assert(aproximadamenteIguales(restar(sumar(a, b), b), a));
    assert(aproximadamenteIguales(multiplicar(a, 2), sumar(a, a)));
    assert(aproximadamenteIguales(multiplicar(a, 0), Matrix3{}));
    assert(aproximadamenteIguales(transponer(a), transpuesta));
    comprobarVector(multiplicar(a, Vector3{1, 2, 3}), {14, 14, 17});
    assert(abs(determinante(a) - 1) < 1e-10);
    assert(abs(determinante(b) + 4) < 1e-10);
    assert(abs(determinante(producto) + 4) < 1e-9);

    Matrix3 inversa;
    assert(invertir(a, inversa));
    assert(aproximadamenteIguales(inversa, inversaEsperada));
    assert(aproximadamenteIguales(multiplicar(a, inversa), identidad));
    assert(aproximadamenteIguales(multiplicar(inversa, a), identidad));
    // Es valido invertir sobre el mismo objeto.
    Matrix3 copia = a;
    assert(invertir(copia, copia));
    assert(aproximadamenteIguales(copia, inversaEsperada));

    Matrix3 singular = {{{1, 2, 3}, {2, 4, 6}, {3, 6, 9}}};
    inversa = identidad;
    assert(!invertir(singular, inversa));
    assert(aproximadamenteIguales(inversa, identidad));
    assert(determinante(singular) == 0);
    assert(!invertir(Matrix3{}, inversa));

    // Una escala global pequena no debe confundirse con singularidad.
    Matrix3 pequena = multiplicar(identidad, 1e-100);
    assert(invertir(pequena, inversa));
    assert(aproximadamenteIguales(multiplicar(pequena, inversa), identidad));
    Matrix3 casiSingular = {{{1, 1, 0}, {1, 1 + 1e-12, 0}, {0, 0, 1}}};
    assert(!invertir(casiSingular, inversa));
    assert(invertir(casiSingular, inversa, 0));

    Matrix3 aproximada = a;
    aproximada.elementos[0][0] += 1e-12;
    assert(aproximadamenteIguales(a, aproximada));
    assert(!aproximadamenteIguales(a, aproximada, 0));
    assert(!aproximadamenteIguales(a, a, -1));
    assert(!invertir(a, inversa, -1));
    Matrix3 noFinita = a;
    noFinita.elementos[0][0] = numeric_limits<double>::infinity();
    assert(!invertir(noFinita, inversa));
    assert(!aproximadamenteIguales(noFinita, noFinita));
    assert(isnan(determinante(noFinita)));
    double nan = numeric_limits<double>::quiet_NaN();
    assert(!invertir(a, inversa, nan));
    assert(!aproximadamenteIguales(a, a, nan));
}


void probarMatrices4() {

    Matrix4 a = {{{1, 2, 3, 7}, {0, 1, 4, -2}, {5, 6, 0, 1}, {0, 0, 0, 1}}};
    Matrix4 inversaEsperada = {{{-24, 18, 5, 199}, {20, -15, -4, -166},
                               {-5, 4, 1, 42}, {0, 0, 0, 1}}};
    Matrix4 identidad = identidad4();
    assert(aproximadamenteIguales(multiplicar(a, identidad), a));
    assert(aproximadamenteIguales(multiplicar(identidad, a), a));
    assert(aproximadamenteIguales(restar(sumar(a, identidad), identidad), a));
    assert(aproximadamenteIguales(multiplicar(a, -2), restar(Matrix4{}, sumar(a, a))));
    Matrix4 transpuesta = {{{1, 0, 5, 0}, {2, 1, 6, 0}, {3, 4, 0, 0}, {7, -2, 1, 1}}};
    assert(aproximadamenteIguales(transponer(a), transpuesta));
    assert(aproximadamenteIguales(transponer(transponer(a)), a));
    comprobarVector(multiplicar(a, Vector4{1, 2, 3, 1}), {21, 12, 18, 1});
    comprobarVector(multiplicar(a, Vector4{1, 2, 3, 0}), {14, 14, 17, 0});
    assert(abs(determinante(a) - 1) < 1e-10);
    Matrix4 inversa;
    assert(invertir(a, inversa));
    assert(aproximadamenteIguales(inversa, inversaEsperada));
    assert(aproximadamenteIguales(multiplicar(a, inversa), identidad));
    assert(aproximadamenteIguales(multiplicar(inversa, a), identidad));

    // Matriz no afin con ceros diagonales: exige intercambios de filas.
    Matrix4 permutacion = {{{0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}, {1, 0, 0, 0}}};
    Matrix4 productoDerecha = {{{7, 1, 2, 3}, {-2, 0, 1, 4}, {1, 5, 6, 0}, {1, 0, 0, 0}}};
    Matrix4 productoIzquierda = {{{0, 1, 4, -2}, {5, 6, 0, 1}, {0, 0, 0, 1}, {1, 2, 3, 7}}};
    assert(aproximadamenteIguales(multiplicar(a, permutacion), productoDerecha));
    assert(aproximadamenteIguales(multiplicar(permutacion, a), productoIzquierda));
    assert(determinante(permutacion) == -1);
    assert(invertir(permutacion, inversa));
    assert(aproximadamenteIguales(inversa, transponer(permutacion)));
    comprobarVector(multiplicar(permutacion, Vector4{1, 2, 3, 4}), {2, 3, 4, 1});

    Matrix4 singular = a;
    for (int columna = 0; columna < 4; columna++) {
        singular.elementos[1][columna] = singular.elementos[0][columna];
    }
    inversa = identidad;
    assert(!invertir(singular, inversa));
    assert(aproximadamenteIguales(inversa, identidad));
    assert(determinante(singular) == 0);
    assert(!invertir(Matrix4{}, inversa));
    assert(!invertir(a, inversa, -1));
    assert(!aproximadamenteIguales(a, a, -1));
    Matrix4 noFinita = a;
    noFinita.elementos[2][1] = numeric_limits<double>::quiet_NaN();
    assert(!invertir(noFinita, inversa));
    assert(!aproximadamenteIguales(noFinita, noFinita));

    // Comparacion relativa y proteccion frente al desbordamiento de a - b.
    Matrix4 grande = multiplicar(identidad, 1e300);
    Matrix4 cercana = multiplicar(identidad, 1e300 * (1 + 1e-12));
    assert(aproximadamenteIguales(grande, cercana));
    assert(!aproximadamenteIguales(grande, multiplicar(grande, -1)));
}


void probarTransformaciones() {

    double angulo = gradosARadianes(90);
    Matrix4 traslacion = matrizTraslacion({5, -2, 8});
    comprobarVector(transformarPunto(traslacion, {1, 2, 3}), {6, 0, 11});
    comprobarVector(transformarDireccion(traslacion, {1, 2, 3}), {1, 2, 3});
    comprobarVector(transformarPunto(matrizEscalamiento({2, 2, 2}), {1, 2, 3}), {2, 4, 6});
    comprobarVector(transformarPunto(matrizEscalamiento({2, 3, 4}), {1, 2, 3}), {2, 6, 12});
    comprobarVector(transformarDireccion(matrizEscalamiento({2, 3, 4}), {1, 2, 3}), {2, 6, 12});
    comprobarVector(transformarPunto(matrizRotacionX(angulo), {0, 1, 0}), {0, 0, 1});
    comprobarVector(transformarPunto(matrizRotacionY(angulo), {0, 0, 1}), {1, 0, 0});
    comprobarVector(transformarPunto(matrizRotacionZ(angulo), {1, 0, 0}), {0, 1, 0});
    comprobarVector(transformarPunto(matrizRotacionX(-angulo), {0, 1, 0}), {0, 0, -1});
    comprobarVector(transformarPunto(matrizRotacionY(-angulo), {0, 0, 1}), {-1, 0, 0});
    comprobarVector(transformarPunto(matrizRotacionZ(-angulo), {1, 0, 0}), {0, -1, 0});
    for (Matrix4 rotacion : {matrizRotacionX(angulo), matrizRotacionY(angulo), matrizRotacionZ(angulo)}) {
        assert(abs(determinante(rotacion) - 1) < 1e-10);
        assert(aproximadamenteIguales(multiplicar(transponer(rotacion), rotacion), identidad4()));
    }

    Transformacion transformacion;
    assert(aproximadamenteIguales(componerTransformacion(transformacion), identidad4()));
    transformacion.posicion = {10, 20, 30};
    transformacion.rotacion = {angulo, angulo, angulo};
    transformacion.escala = {2, 3, 4};
    Matrix4 compuesta = componerTransformacion(transformacion);
    // (1,2,3) -> S:(2,6,12) -> Rx:(2,-12,6) -> Ry:(6,-12,-2)
    // -> Rz:(12,6,-2) -> T:(22,26,28).
    comprobarVector(transformarPunto(compuesta, {1, 2, 3}), {22, 26, 28});
    comprobarVector(transformarDireccion(compuesta, {1, 2, 3}), {12, 6, -2});
    Matrix4 inversa;
    assert(invertir(compuesta, inversa));
    comprobarVector(transformarPunto(inversa, transformarPunto(compuesta, {1, 2, 3})), {1, 2, 3});
    assert(aproximadamenteIguales(multiplicar(compuesta, inversa), identidad4()));
    assert(abs(determinante(compuesta) - 24) < 1e-9);

    Matrix4 primeroEscala = multiplicar(traslacion, matrizEscalamiento({2, 2, 2}));
    Matrix4 primeroTraslacion = multiplicar(matrizEscalamiento({2, 2, 2}), traslacion);
    comprobarVector(transformarPunto(primeroEscala, {1, 2, 3}), {7, 2, 14});
    comprobarVector(transformarPunto(primeroTraslacion, {1, 2, 3}), {12, 0, 22});
    assert(!invertir(matrizEscalamiento({1, 0, 1}), inversa));
    // Reflexion valida; cambia la orientacion pero sigue siendo invertible.
    assert(invertir(matrizEscalamiento({-1, 2, 1}), inversa));
}


Vector3 normalTriangulo(const Malla& malla, const Triangulo& triangulo) {

    Vector3 a = malla.vertices[triangulo.indices[0]].posicion;
    Vector3 b = malla.vertices[triangulo.indices[1]].posicion;
    Vector3 c = malla.vertices[triangulo.indices[2]].posicion;
    return productoCruzado(restar(b, a), restar(c, a));
}


void comprobarMallaCerrada(const Malla& malla, Vector3 interior) {

    assert(validarMalla(malla));
    // Cada arista debe aparecer dos veces, en sentidos opuestos.
    map<pair<size_t, size_t>, pair<int, int>> aristas;
    for (const Triangulo& triangulo : malla.triangulos) {
        Vector3 centro = {0, 0, 0};
        for (size_t indice : triangulo.indices) {
            assert(indice < malla.vertices.size());
            centro = sumar(centro, malla.vertices[indice].posicion);
        }
        centro = dividir(centro, 3);
        assert(productoPunto(normalTriangulo(malla, triangulo), restar(centro, interior)) > 0);
        for (size_t i = 0; i < 3; i++) {
            size_t a = triangulo.indices[i];
            size_t b = triangulo.indices[(i + 1) % 3];
            auto& registro = aristas[{min(a, b), max(a, b)}];
            registro.first++;
            registro.second += a < b ? 1 : -1;
        }
    }
    for (const auto& registro : aristas) {
        assert(registro.second.first == 2 && registro.second.second == 0);
    }
    // Caracteristica de Euler de una superficie cerrada con topologia esferica.
    assert(malla.vertices.size() + malla.triangulos.size() == aristas.size() + 2);
}


void probarGeometria() {

    Malla plano = generarPlano(4, 6);
    assert(validarMalla(plano));
    assert(plano.vertices.size() == 4 && plano.triangulos.size() == 2);
    for (const Triangulo& triangulo : plano.triangulos) {
        comprobarVector(normalizar(normalTriangulo(plano, triangulo)), {0, 1, 0});
    }
    for (const Vertice& vertice : plano.vertices) {
        assert(vertice.posicion.y == 0);
        assert(abs(vertice.posicion.x) == 2 && abs(vertice.posicion.z) == 3);
    }

    Malla cubo = generarCubo(2);
    assert(cubo.vertices.size() == 8 && cubo.triangulos.size() == 12);
    comprobarMallaCerrada(cubo, {0, 0, 0});
    for (const Vertice& vertice : cubo.vertices) {
        Vector3 posicion = vertice.posicion;
        assert(abs(posicion.x) == 1 && abs(posicion.y) == 1 && abs(posicion.z) == 1);
    }
    Malla piramide = generarPiramide(4, 6, 8);
    assert(piramide.vertices.size() == 5 && piramide.triangulos.size() == 6);
    comprobarMallaCerrada(piramide, {0, 2, 0});
    comprobarVector(piramide.vertices.back().posicion, {0, 8, 0});

    for (int sectores : {3, 8, 24}) {
        for (int franjas : {2, 3, 12}) {
            Malla esfera = generarEsfera(2, sectores, franjas);
            size_t anillos = size_t(sectores) * size_t(franjas - 1);
            assert(esfera.vertices.size() == 2 + anillos);
            assert(esfera.triangulos.size() == 2 * anillos);
            comprobarMallaCerrada(esfera, {0, 0, 0});
            int polos = 0;
            for (const Vertice& vertice : esfera.vertices) {
                Vector3 posicion = vertice.posicion;
                assert(abs(magnitud(posicion) - 2) < 1e-10);
                if (posicion.x == 0 && posicion.z == 0)
                    polos++;
            }
            assert(polos == 2);
        }
    }
    assert(validarMalla(generarEsfera(1)));
    double infinito = numeric_limits<double>::infinity();
    double nan = numeric_limits<double>::quiet_NaN();
    for (double invalido : {0.0, -1.0, infinito, nan}) {
        assert(generarCubo(invalido).vertices.empty());
        assert(generarPlano(invalido, 1).vertices.empty());
        assert(generarPlano(1, invalido).vertices.empty());
        assert(generarPiramide(invalido, 1, 1).vertices.empty());
        assert(generarPiramide(1, invalido, 1).vertices.empty());
        assert(generarPiramide(1, 1, invalido).vertices.empty());
        assert(generarEsfera(invalido).vertices.empty());
    }
    assert(generarEsfera(1, 2, 12).vertices.empty());
    assert(generarEsfera(1, -3, 12).vertices.empty());
    assert(generarEsfera(1, 8, 1).vertices.empty());
    assert(generarEsfera(1, 8, -1).vertices.empty());
    assert(generarCubo(1e-300).vertices.empty());
    assert(generarCubo(1e300).vertices.empty());
    assert(!validarMalla(Malla{}));
    Malla invalida = cubo;
    invalida.triangulos[0].indices[0] = cubo.vertices.size();
    assert(!validarMalla(invalida));
    invalida = cubo;
    invalida.triangulos[0].indices[0] = invalida.triangulos[0].indices[1];
    assert(!validarMalla(invalida));
    invalida = cubo;
    invalida.vertices[0].posicion.x = nan;
    assert(!validarMalla(invalida));
    invalida.vertices = {{{0, 0, 0}}, {{1, 1, 1}}, {{2, 2, 2}}};
    invalida.triangulos = {{{0, 1, 2}}};
    assert(!validarMalla(invalida));
}

}


void probarFundamentos3D() {

    probarMatrices3();
    probarMatrices4();
    probarTransformaciones();
    probarGeometria();
}
