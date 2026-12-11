#include <algorithm>
#include <cmath>
#include <tuple>
#include <limits>

#include "clipping.h"
#include "math_utils.h"

using namespace std;

namespace {

bool verticeValido(const VerticeClip& vertice) {

    return esFinito(vertice.posicion) && esFinito(vertice.atributo) && esFinito(vertice.normal)
        && esFinito(vertice.ambiental) && esFinito(vertice.difusa) && esFinito(vertice.especular);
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


void agregarVertice(PoligonoClip& poligono, const VerticeClip& vertice) {

    if (poligono.cantidad < poligono.vertices.size()
        && (poligono.cantidad == 0 || !mismaPosicion(poligono.vertices[poligono.cantidad - 1], vertice)))
        poligono.vertices[poligono.cantidad++] = vertice;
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
    interseccion.normal = interpolarLineal(primero.normal, segundo.normal, parametro);
    interseccion.ambiental = interpolarLineal(primero.ambiental, segundo.ambiental, parametro);
    interseccion.difusa = interpolarLineal(primero.difusa, segundo.difusa, parametro);
    interseccion.especular = interpolarLineal(primero.especular, segundo.especular, parametro);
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


PoligonoClip recortarTrianguloFijo(VerticeClip a, VerticeClip b, VerticeClip c) {

    if (!verticeValido(a) || !verticeValido(b) || !verticeValido(c))
        return {};
    PoligonoClip vertices;
    vertices.vertices[0] = a;
    vertices.vertices[1] = b;
    vertices.vertices[2] = c;
    vertices.cantidad = 3;
    const auto& planos = planosVision();
    for (size_t i = 0; i < planos.size() && vertices.cantidad != 0; i++) {
        PoligonoClip salida;
        VerticeClip anterior = vertices.vertices[vertices.cantidad - 1];
        double distanciaAnterior = evaluarPlano(anterior.posicion, planos[i]);
        if (!isfinite(distanciaAnterior))
            return {};
        for (size_t indice = 0; indice < vertices.cantidad; indice++) {
            const VerticeClip& actual = vertices.vertices[indice];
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
        if (salida.cantidad > 1 && mismaPosicion(salida.vertices[0], salida.vertices[salida.cantidad - 1]))
            salida.cantidad--;
        vertices = std::move(salida);
    }
    if (vertices.cantidad < 3)
        return {};
    return vertices;
}


vector<VerticeClip> recortarTriangulo(VerticeClip a, VerticeClip b, VerticeClip c) {

    PoligonoClip poligono = recortarTrianguloFijo(a, b, c);
    return {poligono.vertices.begin(), poligono.vertices.begin() + poligono.cantidad};
}
