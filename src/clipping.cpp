#include <algorithm>
#include <cmath>
#include <tuple>
#include <limits>

#include "clipping.h"
#include "math_utils.h"

using namespace std;

namespace {

bool verticeValido(const VerticeClip& vertice) {

    return esFinito(vertice.posicion) && esFinito(vertice.atributo);
}


void ajustarPlano(VerticeClip& vertice, size_t plano) {

    // Evita residuos numericos fuera del plano que se acaba de recortar.
    Vector4& punto = vertice.posicion;
    if (plano == 0) punto.x = -punto.w;
    if (plano == 1) punto.x = punto.w;
    if (plano == 2) punto.y = -punto.w;
    if (plano == 3) punto.y = punto.w;
    if (plano == 4) punto.z = 0;
    if (plano == 5) punto.z = punto.w;

    // Una esquina puede pertenecer a varios planos. Ajustar residuos de maquina
    // evita crear dos vertices casi iguales y un abanico con triangulos diminutos.
    double escala = max({abs(punto.x), abs(punto.y), abs(punto.z), abs(punto.w)});
    double tolerancia = 32 * numeric_limits<double>::epsilon() * escala;
    if (abs(punto.x + punto.w) <= tolerancia) punto.x = -punto.w;
    if (abs(punto.x - punto.w) <= tolerancia) punto.x = punto.w;
    if (abs(punto.y + punto.w) <= tolerancia) punto.y = -punto.w;
    if (abs(punto.y - punto.w) <= tolerancia) punto.y = punto.w;
    if (abs(punto.z) <= tolerancia) punto.z = 0;
    if (abs(punto.z - punto.w) <= tolerancia) punto.z = punto.w;
}


bool mismaPosicion(const VerticeClip& a, const VerticeClip& b) {

    return a.posicion.x == b.posicion.x && a.posicion.y == b.posicion.y
        && a.posicion.z == b.posicion.z && a.posicion.w == b.posicion.w;
}


void agregarVertice(vector<VerticeClip>& vertices, const VerticeClip& vertice) {

    if (vertices.empty() || !mismaPosicion(vertices.back(), vertice))
        vertices.push_back(vertice);
}

}


const vector<Vector4>& planosVision() {

    static const vector<Vector4> planos = {{1, 0, 0, 1}, {-1, 0, 0, 1},
                                           {0, 1, 0, 1}, {0, -1, 0, 1},
                                           {0, 0, 1, 0}, {0, 0, -1, 1}};
    return planos;
}


double evaluarPlano(Vector4 posicion, Vector4 plano) {

    return posicion.x * plano.x + posicion.y * plano.y
         + posicion.z * plano.z + posicion.w * plano.w;
}


bool intersectarPlano(const VerticeClip& a, const VerticeClip& b, Vector4 plano, VerticeClip& resultado) {

    if (!verticeValido(a) || !verticeValido(b) || !esFinito(plano))
        return false;
    // Orden canonico: una arista compartida produce la misma interseccion al invertirla.
    VerticeClip primero = a;
    VerticeClip segundo = b;
    Vector4 p = a.posicion, q = b.posicion;
    if (tie(p.x, p.y, p.z, p.w) > tie(q.x, q.y, q.z, q.w))
        swap(primero, segundo);
    double distanciaA = evaluarPlano(primero.posicion, plano);
    double distanciaB = evaluarPlano(segundo.posicion, plano);
    double diferencia = distanciaA - distanciaB;
    if (!isfinite(diferencia) || diferencia == 0)
        return false;
    double parametro = distanciaA / diferencia;
    if (!isfinite(parametro) || parametro < 0 || parametro > 1)
        return false;
    VerticeClip interseccion = {interpolarLineal(primero.posicion, segundo.posicion, parametro),
                               interpolarLineal(primero.atributo, segundo.atributo, parametro)};
    if (!verticeValido(interseccion))
        return false;
    resultado = interseccion;
    return true;
}


bool recortarSegmento(VerticeClip& a, VerticeClip& b) {

    if (!verticeValido(a) || !verticeValido(b))
        return false;
    VerticeClip inicio = a, fin = b;
    const auto& planos = planosVision();
    for (size_t i = 0; i < planos.size(); i++) {
        double distanciaA = evaluarPlano(inicio.posicion, planos[i]);
        double distanciaB = evaluarPlano(fin.posicion, planos[i]);
        if (!isfinite(distanciaA) || !isfinite(distanciaB))
            return false;
        if (distanciaA < 0 && distanciaB < 0)
            return false;
        if ((distanciaA < 0) != (distanciaB < 0)) {
            VerticeClip interseccion;
            if (!intersectarPlano(inicio, fin, planos[i], interseccion))
                return false;
            ajustarPlano(interseccion, i);
            if (distanciaA < 0)
                inicio = interseccion;
            else
                fin = interseccion;
        }
    }
    a = inicio;
    b = fin;
    return true;
}


vector<VerticeClip> recortarTriangulo(VerticeClip a, VerticeClip b, VerticeClip c) {

    if (!verticeValido(a) || !verticeValido(b) || !verticeValido(c))
        return {};
    vector<VerticeClip> vertices = {a, b, c};
    const auto& planos = planosVision();
    for (size_t i = 0; i < planos.size() && !vertices.empty(); i++) {
        vector<VerticeClip> salida;
        VerticeClip anterior = vertices.back();
        double distanciaAnterior = evaluarPlano(anterior.posicion, planos[i]);
        if (!isfinite(distanciaAnterior))
            return {};
        for (const VerticeClip& actual : vertices) {
            double distanciaActual = evaluarPlano(actual.posicion, planos[i]);
            if (!isfinite(distanciaActual))
                return {};
            if ((distanciaAnterior < 0) != (distanciaActual < 0)) {
                VerticeClip interseccion;
                if (!intersectarPlano(anterior, actual, planos[i], interseccion))
                    return {};
                ajustarPlano(interseccion, i);
                agregarVertice(salida, interseccion);
            }
            if (distanciaActual >= 0)
                agregarVertice(salida, actual);
            anterior = actual;
            distanciaAnterior = distanciaActual;
        }
        if (salida.size() > 1 && mismaPosicion(salida.front(), salida.back()))
            salida.pop_back();
        vertices = std::move(salida);
    }
    if (vertices.size() < 3)
        return {};
    return vertices;
}
