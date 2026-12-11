#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include "type.h"

// Todas estas operaciones son O(1). No modifican los argumentos.
Vector2 sumar(Vector2 a, Vector2 b);
Vector3 sumar(Vector3 a, Vector3 b);

Vector2 restar(Vector2 a, Vector2 b);
Vector3 restar(Vector3 a, Vector3 b);

Vector2 multiplicar(Vector2 vector, double escalar);
Vector3 multiplicar(Vector3 vector, double escalar);


// Dividir entre cero y normalizar un vector nulo devuelven el vector cero.
Vector2 dividir(Vector2 vector, double escalar);
Vector3 dividir(Vector3 vector, double escalar);

double magnitudCuadrada(Vector2 vector);
double magnitudCuadrada(Vector3 vector);

double magnitud(Vector2 vector);
double magnitud(Vector3 vector);

Vector2 normalizar(Vector2 vector);
Vector3 normalizar(Vector3 vector);

double distancia(Vector2 a, Vector2 b);
double distancia(Vector3 a, Vector3 b);

double productoPunto(Vector2 a, Vector2 b);
double productoPunto(Vector3 a, Vector3 b);


// En 2D devuelve el determinante; en 3D devuelve el vector perpendicular.
double productoCruzado(Vector2 a, Vector2 b);
Vector3 productoCruzado(Vector3 a, Vector3 b);


// El parametro t no se limita: fuera de [0, 1] se extrapola.
Vector2 interpolarLineal(Vector2 a, Vector2 b, double t);
Vector3 interpolarLineal(Vector3 a, Vector3 b, double t);


// Area orientada doble de (a, b, punto), positiva a la izquierda de a -> b.
double funcionArista(Vector2 a, Vector2 b, Vector2 punto);


// Pesos de a, b, c en coordenadas.x, .y, .z. Permite puntos exteriores.
// Devuelve false y pesos cero si el area es cero o no finita.
bool calcularBaricentricas(Vector2 punto, Vector2 a, Vector2 b, Vector2 c, Vector3& coordenadas);

// Utilidades compartidas por proyeccion, camara y clipping. O(1).
bool esFinito(Vector3 vector);
bool esFinito(Vector4 vector);
Vector4 interpolarLineal(Vector4 a, Vector4 b, double t);


Vector3 multiplicarComponentes(Vector3 a, Vector3 b);


double gradosARadianes(double grados);

#endif
