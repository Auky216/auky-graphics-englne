#ifndef GEOMETRY_H
#define GEOMETRY_H

#include "mesh.h"

// Devuelven malla vacia si las dimensiones no son positivas/finitas o si la
// geometria resultante tiene triangulos degenerados/no representables.
// Orientacion exterior segun (b - a) x (c - a), sin dibujar en el framebuffer.
// Plano XZ centrado en el origen, orientado hacia +Y. O(1).
Malla generarPlano(double ancho, double profundidad);

// Cubo centrado en el origen, 8 vertices y 12 triangulos. O(1).
Malla generarCubo(double lado);

// Base XZ centrada en el origen (y = 0), cuspide en (0, altura, 0). O(1).
Malla generarPiramide(double ancho, double profundidad, double altura);


// Esfera centrada en el origen, eje polar Y. Minimos: 3 sectores y 2 franjas.
// Polos unicos, sin duplicar la costura: 2 + sectores * (franjas - 1) vertices,
// 2 * sectores * (franjas - 1) triangulos. Coste y memoria O(sectores * franjas).
// Conteos no representables o subdivisiones invalidas: malla vacia.
// Las asignaciones de memoria pueden lanzar std::bad_alloc/std::length_error.
Malla generarEsfera(double radio, int sectores = 24, int franjas = 12);


// O(vertices + triangulos), memoria O(1). Rechaza mallas vacias, coordenadas
// no finitas, indices invalidos/repetidos y triangulos con area cero/no finita.
// No exige que sea cerrada ni comprueba por si sola su orientacion exterior.
bool validarMalla(const Malla& malla);

// O(1). Normal unitaria; triangulo degenerado/no finito devuelve cero.
Vector3 calcularNormalCara(Vector3 a, Vector3 b, Vector3 c);
// O(vertices + triangulos), ponderacion por area. Ignora indices/caras invalidas.
void calcularNormalesVertices(Malla& malla);

#endif
