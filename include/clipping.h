#ifndef CLIPPING_H
#define CLIPPING_H

#include <vector>
#include <array>
#include "type.h"

struct VerticeClip {
    Vector4 posicion;
    // Atributos interpolados con el mismo parametro antes de dividir por w.
    Vector3 atributo = {0, 0, 0}; // Posicion mundo en la pasada de camara.
    Vector3 normal = {0, 0, 0};
    Vector3 ambiental = {0, 0, 0};
    Vector3 difusa = {0, 0, 0};
    Vector3 especular = {0, 0, 0};
};


// Interior: producto plano.posicion >= 0. Planos homogeneos, sin normalizarlos.
// Orden: izquierda, derecha, inferior, superior, cercano, lejano.
const std::vector<Vector4>& planosVision();
double evaluarPlano(Vector4 posicion, Vector4 plano);

// O(1). Interseccion dentro del segmento; false si paralelo, exterior o no finito.
// No cambia resultado en caso de fallo. Interpola posicion y atributo con el mismo t.
bool intersectarPlano(const VerticeClip& a, const VerticeClip& b, Vector4 plano, VerticeClip& resultado);


// O(6). Recorta contra -w<=x<=w, -w<=y<=w, 0<=z<=w.
// false: segmento invisible/invalido; no modifica los extremos.
bool recortarSegmento(VerticeClip& a, VerticeClip& b);

// Sutherland-Hodgman: devuelve el poligono convexo recortado, o vacio si invisible.
// Numero de planos y vertices acotado para un triangulo: O(1).
// El renderer triangula el poligono en abanico despues del clipping.
std::vector<VerticeClip> recortarTriangulo(VerticeClip a, VerticeClip b, VerticeClip c);

// Hasta 3 + 6 vertices; capacidad holgada fija para eliminar malloc por triangulo.
struct PoligonoClip {
    std::array<VerticeClip, 12> vertices;
    std::size_t cantidad = 0;
};

PoligonoClip recortarTrianguloFijo(VerticeClip a, VerticeClip b, VerticeClip c);

#endif
