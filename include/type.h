#ifndef TIPOS_H
#define TIPOS_H

struct Color {
    int rojo;
    int verde;
    int azul;
};

struct Vector2 {
    double x;
    double y;
};

struct Vector3 {
    double x;
    double y;
    double z;
};

struct Vector4 {
    double x;
    double y;
    double z;
    double w;
};

// Almacenamiento por filas: elementos[fila][columna]. Inicializacion a cero.
// Vectores columna: resultado = matriz * vector; A * B aplica primero B.
struct Matrix3 {
    double elementos[3][3] = {};
};

struct Matrix4 {
    double elementos[4][4] = {};
};

struct Esfera {
    Vector3 centro;
    double radio;
};

#endif
