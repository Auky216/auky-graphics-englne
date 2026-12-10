#ifndef MATRIX_H
#define MATRIX_H

#include "type.h"

// Todas las operaciones son O(1) para estos tamanos fijos y no usan memoria dinamica.
Matrix3 identidad3();
Matrix4 identidad4();


Matrix3 sumar(const Matrix3& a, const Matrix3& b);
Matrix4 sumar(const Matrix4& a, const Matrix4& b);

Matrix3 restar(const Matrix3& a, const Matrix3& b);
Matrix4 restar(const Matrix4& a, const Matrix4& b);

Matrix3 multiplicar(const Matrix3& matriz, double escalar);
Matrix4 multiplicar(const Matrix4& matriz, double escalar);


// C[fila][columna] = suma de A[fila][k] * B[k][columna].
// A * B aplica B antes que A al multiplicar un vector columna.
Matrix3 multiplicar(const Matrix3& a, const Matrix3& b);
Matrix4 multiplicar(const Matrix4& a, const Matrix4& b);

Vector3 multiplicar(const Matrix3& matriz, Vector3 vector);
Vector4 multiplicar(const Matrix4& matriz, Vector4 vector);


Matrix3 transponer(const Matrix3& matriz);
Matrix4 transponer(const Matrix4& matriz);

// Eliminacion gaussiana con pivoteo parcial. Singular exacta: 0; entrada no finita: NaN.
double determinante(const Matrix3& matriz);
double determinante(const Matrix4& matriz);


// Gauss-Jordan con pivoteo parcial escalado. Tolerancia relativa por fila.
// false si hay pivote nulo/casi nulo, tolerancia invalida o valores no finitos.
// En caso de fallo, resultado queda sin modificar. Tolerancia cero: solo pivotes nulos.
bool invertir(const Matrix3& matriz, Matrix3& resultado, double tolerancia = 1e-10);
bool invertir(const Matrix4& matriz, Matrix4& resultado, double tolerancia = 1e-10);


// |a-b| <= tolerancia * max(1, |a|, |b|), por componente.
// Tolerancia negativa/no finita y componentes no finitos devuelven false.
bool aproximadamenteIguales(const Matrix3& a, const Matrix3& b, double tolerancia = 1e-10);
bool aproximadamenteIguales(const Matrix4& a, const Matrix4& b, double tolerancia = 1e-10);

#endif
