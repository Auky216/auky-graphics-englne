#ifndef MESH_H
#define MESH_H

#include <array>
#include <cstddef>
#include <vector>

#include "type.h"

struct Vertice {
    Vector3 posicion;
    Vector3 normal = {0, 0, 0};
};

// Indices base cero dentro del vector de vertices de la malla.
struct Triangulo {
    std::array<std::size_t, 3> indices;
};

struct Malla {
    std::vector<Vertice> vertices;
    std::vector<Triangulo> triangulos;
    bool normalesPorCara = false; // Conserva aristas duras sin duplicar indices.
    std::vector<Vector3> normalesCaras = {}; // Cache de geometria estatica.
};

#endif
