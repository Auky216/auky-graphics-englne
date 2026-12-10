#include <algorithm>
#include <cmath>
#include <tuple>
#include <vector>

#include "renderer3D.h"
#include "projection.h"
#include "clipping.h"
#include "depthbuffer.h"
#include "framebuffer.h"
#include "rasterization.h"

using namespace std;

namespace {

struct VerticePantalla {
    Vector3 posicion;
    double inversoW;
    // Preparado para atributo = suma(peso * atributo/w) / suma(peso/w).
    Vector3 atributoSobreW;
};


bool proyectarVertice(const VerticeClip& vertice, VerticePantalla& resultado) {

    Vector3 normalizada;
    double inversoW;
    if (!dividirPerspectiva(vertice.posicion, normalizada, inversoW))
        return false;
    // El clipping ya limito el volumen; saturar residuos de redondeo en sus bordes.
    normalizada.x = clamp(normalizada.x, -1.0, 1.0);
    normalizada.y = clamp(normalizada.y, -1.0, 1.0);
    normalizada.z = clamp(normalizada.z, 0.0, 1.0);
    Vector3 pantalla;
    if (!transformarViewport(normalizada, pantalla))
        return false;
    resultado = {pantalla, inversoW, multiplicar(vertice.atributo, inversoW)};
    return esFinito(resultado.atributoSobreW);
}


void pintarFragmento(int x, int y, double profundidad, Color color) {

    if (probarProfundidad(x, y, profundidad)) {
        pintarPixel(x, y, color);
        return;
    }
    // Desempate determinista para superficies exactamente coplanares: menor RGB.
    // No usar epsilon: una comparacion aproximada puede dejar de ser transitiva.
    if (dentroDePantalla(x, y) && isfinite(profundidad)
        && profundidad == obtenerProfundidad(x, y)) {
        Color actual = obtenerPixel(x, y);
        if (tie(color.rojo, color.verde, color.azul) < tie(actual.rojo, actual.verde, actual.azul))
            pintarPixel(x, y, color);
    }
}


void pintarArista(VerticePantalla a, VerticePantalla b, Color color) {

    if (tie(a.posicion.x, a.posicion.y) > tie(b.posicion.x, b.posicion.y))
        swap(a, b);
    Rasterizacion::recorrerSegmento({a.posicion.x, a.posicion.y}, {b.posicion.x, b.posicion.y},
        [a, b, color](int x, int y, double parametro) {
            double profundidad = (1 - parametro) * a.posicion.z + parametro * b.posicion.z;
            pintarFragmento(x, y, profundidad, color);
        });
}


void pintarCara(const VerticePantalla& a, const VerticePantalla& b, const VerticePantalla& c, Color color) {

    Rasterizacion::recorrerTriangulo({a.posicion.x, a.posicion.y}, {b.posicion.x, b.posicion.y},
        {c.posicion.x, c.posicion.y}, [a, b, c, color](int x, int y, Vector3 pesos) {
            // Z NDC es afin en pantalla: NO dividirlo otra vez por la suma de 1/w.
            double profundidad = pesos.x * a.posicion.z + pesos.y * b.posicion.z
                               + pesos.z * c.posicion.z;
            double inversoW = pesos.x * a.inversoW + pesos.y * b.inversoW + pesos.z * c.inversoW;
            if (inversoW > 0 && isfinite(inversoW))
                pintarFragmento(x, y, clamp(profundidad, 0.0, 1.0), color);
        });
}

}


void iniciarFotograma(Color fondo) {

    limpiarPantalla(fondo);
    limpiarProfundidad();
}


void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color, const ConfiguracionRender3D& configuracion) {

    Matrix4 matriz = multiplicar(proyeccion, multiplicar(vista, modelo));
    vector<VerticeClip> vertices;
    vertices.reserve(malla.vertices.size());
    for (const Vertice& vertice : malla.vertices) {
        Vector3 punto = vertice.posicion;
        vertices.push_back({multiplicar(matriz, Vector4{punto.x, punto.y, punto.z, 1}), punto});
    }

    for (const Triangulo& triangulo : malla.triangulos) {
        size_t a = triangulo.indices[0], b = triangulo.indices[1], c = triangulo.indices[2];
        if (a >= vertices.size() || b >= vertices.size() || c >= vertices.size())
            continue;
        vector<VerticeClip> poligono = recortarTriangulo(vertices[a], vertices[b], vertices[c]);
        vector<VerticePantalla> pantalla;
        for (const VerticeClip& vertice : poligono) {
            VerticePantalla proyectado;
            if (!proyectarVertice(vertice, proyectado)) {
                pantalla.clear();
                break;
            }
            pantalla.push_back(proyectado);
        }
        if (pantalla.size() < 3)
            continue;

        double area = 0;
        for (size_t i = 1; i + 1 < pantalla.size() && area == 0; i++) {
            area = funcionArista({pantalla[0].posicion.x, pantalla[0].posicion.y},
                                 {pantalla[i].posicion.x, pantalla[i].posicion.y},
                                 {pantalla[i + 1].posicion.x, pantalla[i + 1].posicion.y});
        }
        if (!isfinite(area) || area == 0 || (configuracion.descartarCaras && area < 0))
            continue;
        if (configuracion.modoAlambre) {
            // Contorno del poligono recortado; no agregar diagonales del abanico.
            for (size_t i = 0; i < pantalla.size(); i++) {
                pintarArista(pantalla[i], pantalla[(i + 1) % pantalla.size()], color);
            }
        } else {
            for (size_t i = 1; i + 1 < pantalla.size(); i++) {
                pintarCara(pantalla[0], pantalla[i], pantalla[i + 1], color);
            }
        }
    }
}


void renderizarSegmento(Vector3 a, Vector3 b, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color) {

    Matrix4 matriz = multiplicar(proyeccion, multiplicar(vista, modelo));
    VerticeClip inicio = {multiplicar(matriz, Vector4{a.x, a.y, a.z, 1}), a};
    VerticeClip fin = {multiplicar(matriz, Vector4{b.x, b.y, b.z, 1}), b};
    if (!recortarSegmento(inicio, fin))
        return;
    VerticePantalla primero, segundo;
    if (proyectarVertice(inicio, primero) && proyectarVertice(fin, segundo))
        pintarArista(primero, segundo, color);
}
