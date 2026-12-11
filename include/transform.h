#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "matrix.h"

// Sistema zurdo: X derecha, Y arriba y Z positivo hacia delante de la camara.
// Rotaciones en radianes. A +90 grados: Rx: +Y -> +Z; Ry: +Z -> +X; Rz: +X -> +Y.
struct Transformacion {
    Vector3 posicion = {0, 0, 0};
    Vector3 rotacion = {0, 0, 0};
    Vector3 escala = {1, 1, 1};
};


// Todas las funciones tienen coste O(1); matrices afines y vectores columna.
Matrix4 matrizTraslacion(Vector3 posicion);
Matrix4 matrizEscalamiento(Vector3 escala);

Matrix4 matrizRotacionX(double angulo);
Matrix4 matrizRotacionY(double angulo);
Matrix4 matrizRotacionZ(double angulo);


// T * Rz * Ry * Rx * S: escala local, rotacion X, Y, Z y traslacion al final.
Matrix4 componerTransformacion(const Transformacion& transformacion);


// Solo matrices afines (ultima fila 0, 0, 0, 1). No hacen division de perspectiva.
// Punto: w = 1, recibe traslacion. Direccion: w = 0, ignora traslacion.
// Las direcciones NO se normalizan; una direccion no equivale a una normal.
Vector3 transformarPunto(const Matrix4& matriz, Vector3 punto);
Vector3 transformarDireccion(const Matrix4& matriz, Vector3 direccion);

// O(1). Inversa transpuesta del bloque lineal, calculada una vez por objeto.
// false si singular/no finita; no modifica resultado. Nunca aplica traslacion.
bool crearMatrizNormal(const Matrix4& modelo, Matrix3& resultado);
Vector3 transformarNormal(Vector3 normal, const Matrix3& matrizNormal);

#endif
