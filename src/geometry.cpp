#include <cmath>
#include <limits>

#include "geometry.h"
#include "math_utils.h"

using namespace std;

namespace {

bool dimensionValida(double dimension) {

    return isfinite(dimension) && dimension > 0;
}


void agregarTriangulo(Malla& malla, size_t a, size_t b, size_t c) {

    malla.triangulos.push_back({{a, b, c}});
}


void agregarCara(Malla& malla, size_t a, size_t b, size_t c, size_t d) {

    agregarTriangulo(malla, a, b, c);
    agregarTriangulo(malla, a, c, d);
}

}


bool validarMalla(const Malla& malla) {

    if (malla.vertices.empty() || malla.triangulos.empty())
        return false;

    for (const Vertice& vertice : malla.vertices) {
        Vector3 punto = vertice.posicion;
        if (!isfinite(punto.x) || !isfinite(punto.y) || !isfinite(punto.z))
            return false;
    }
    for (const Triangulo& triangulo : malla.triangulos) {
        size_t a = triangulo.indices[0];
        size_t b = triangulo.indices[1];
        size_t c = triangulo.indices[2];
        if (a >= malla.vertices.size() || b >= malla.vertices.size() || c >= malla.vertices.size())
            return false;
        if (a == b || b == c || c == a)
            return false;

        Vector3 ladoAB = restar(malla.vertices[b].posicion, malla.vertices[a].posicion);
        Vector3 ladoAC = restar(malla.vertices[c].posicion, malla.vertices[a].posicion);
        double areaDoble = magnitud(productoCruzado(ladoAB, ladoAC));
        if (areaDoble == 0 || !isfinite(areaDoble))
            return false;
    }
    return true;
}


Malla generarPlano(double ancho, double profundidad) {

    if (!dimensionValida(ancho) || !dimensionValida(profundidad))
        return {};

    double mitadX = ancho / 2;
    double mitadZ = profundidad / 2;
    Malla malla;
    malla.vertices = {{{-mitadX, 0, -mitadZ}}, {{-mitadX, 0, mitadZ}},
                      {{mitadX, 0, mitadZ}}, {{mitadX, 0, -mitadZ}}};
    agregarCara(malla, 0, 1, 2, 3);
    if (!validarMalla(malla))
        return {};
    calcularNormalesVertices(malla);
    return malla;
}


Malla generarCubo(double lado) {

    if (!dimensionValida(lado))
        return {};

    double mitad = lado / 2;
    Malla malla;
    malla.normalesPorCara = true;
    malla.vertices = {{{-mitad, -mitad, -mitad}}, {{mitad, -mitad, -mitad}},
                      {{mitad, mitad, -mitad}}, {{-mitad, mitad, -mitad}},
                      {{-mitad, -mitad, mitad}}, {{mitad, -mitad, mitad}},
                      {{mitad, mitad, mitad}}, {{-mitad, mitad, mitad}}};
    agregarCara(malla, 0, 3, 2, 1);
    agregarCara(malla, 4, 5, 6, 7);
    agregarCara(malla, 0, 4, 7, 3);
    agregarCara(malla, 1, 2, 6, 5);
    agregarCara(malla, 0, 1, 5, 4);
    agregarCara(malla, 3, 7, 6, 2);
    if (!validarMalla(malla))
        return {};
    calcularNormalesVertices(malla);
    return malla;
}


Malla generarPiramide(double ancho, double profundidad, double altura) {

    if (!dimensionValida(ancho) || !dimensionValida(profundidad) || !dimensionValida(altura))
        return {};

    double mitadX = ancho / 2;
    double mitadZ = profundidad / 2;
    Malla malla;
    malla.normalesPorCara = true;
    malla.vertices = {{{-mitadX, 0, -mitadZ}}, {{-mitadX, 0, mitadZ}},
                      {{mitadX, 0, mitadZ}}, {{mitadX, 0, -mitadZ}}, {{0, altura, 0}}};
    agregarCara(malla, 0, 3, 2, 1);
    agregarTriangulo(malla, 0, 1, 4);
    agregarTriangulo(malla, 1, 2, 4);
    agregarTriangulo(malla, 2, 3, 4);
    agregarTriangulo(malla, 3, 0, 4);
    if (!validarMalla(malla))
        return {};
    calcularNormalesVertices(malla);
    return malla;
}


Malla generarEsfera(double radio, int sectores, int franjas) {

    if (!dimensionValida(radio) || sectores < 3 || franjas < 2)
        return {};

    size_t cantidadSectores = size_t(sectores);
    size_t anillos = size_t(franjas - 1);
    size_t maximo = numeric_limits<size_t>::max();
    // Comprobar las multiplicaciones antes de calcular tamanos o reservar memoria.
    if (anillos > (maximo - 2) / cantidadSectores)
        return {};
    size_t verticesAnillos = anillos * cantidadSectores;
    if (verticesAnillos > maximo / 2)
        return {};
    Malla malla;
    if (verticesAnillos + 2 > malla.vertices.max_size()
        || 2 * verticesAnillos > malla.triangulos.max_size())
        return {};
    malla.vertices.reserve(verticesAnillos + 2);
    malla.triangulos.reserve(2 * verticesAnillos);

    double pi = gradosARadianes(180);
    malla.vertices.push_back({{0, radio, 0}});
    for (int franja = 1; franja < franjas; franja++) {
        double latitud = pi * franja / franjas;
        for (int sector = 0; sector < sectores; sector++) {
            double longitud = 2 * pi * sector / sectores;
            malla.vertices.push_back({{radio * sin(latitud) * cos(longitud),
                                       radio * cos(latitud),
                                       radio * sin(latitud) * sin(longitud)}});
        }
    }
    size_t poloSur = malla.vertices.size();
    malla.vertices.push_back({{0, -radio, 0}});
    for (size_t sector = 0; sector < cantidadSectores; sector++) {
        size_t siguiente = (sector + 1) % cantidadSectores;
        agregarTriangulo(malla, 0, 1 + siguiente, 1 + sector);
        for (size_t anillo = 0; anillo + 1 < anillos; anillo++) {
            size_t actual = 1 + anillo * cantidadSectores;
            size_t inferior = actual + cantidadSectores;
            agregarCara(malla, actual + sector, actual + siguiente,
                        inferior + siguiente, inferior + sector);
        }
        size_t ultimo = 1 + (anillos - 1) * cantidadSectores;
        agregarTriangulo(malla, poloSur, ultimo + sector, ultimo + siguiente);
    }
    if (!validarMalla(malla))
        return {};
    calcularNormalesVertices(malla);
    for (Vertice& vertice : malla.vertices) {
        vertice.normal = normalizar(vertice.posicion);
    }
    return malla;
}


Vector3 calcularNormalCara(Vector3 a, Vector3 b, Vector3 c) {

    Vector3 normal = productoCruzado(restar(b, a), restar(c, a));
    if (!esFinito(normal))
        return {0, 0, 0};
    return normalizar(normal);
}


void calcularNormalesVertices(Malla& malla) {

    for (Vertice& vertice : malla.vertices)
        vertice.normal = {0, 0, 0};
    malla.normalesCaras.assign(malla.triangulos.size(), Vector3{0, 0, 0});
    for (size_t cara = 0; cara < malla.triangulos.size(); cara++) {
        const Triangulo& triangulo = malla.triangulos[cara];
        size_t a = triangulo.indices[0], b = triangulo.indices[1], c = triangulo.indices[2];
        if (a >= malla.vertices.size() || b >= malla.vertices.size() || c >= malla.vertices.size())
            continue;
        // El modulo del producto cruzado es el doble del area de la cara.
        Vector3 normal = productoCruzado(restar(malla.vertices[b].posicion, malla.vertices[a].posicion),
                                         restar(malla.vertices[c].posicion, malla.vertices[a].posicion));
        if (!esFinito(normal))
            continue;
        malla.normalesCaras[cara] = normalizar(normal);
        for (size_t indice : triangulo.indices)
            malla.vertices[indice].normal = sumar(malla.vertices[indice].normal, normal);
    }
    for (Vertice& vertice : malla.vertices)
        vertice.normal = normalizar(vertice.normal);
}
