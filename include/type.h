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

struct Esfera {
    Vector3 centro;
    double radio;
};

#endif
