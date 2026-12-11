#include <cmath>

#include "math_utils.h"

Vector2 sumar(Vector2 a, Vector2 b) {

    return {a.x + b.x, a.y + b.y};
}


Vector3 sumar(Vector3 a, Vector3 b) {

    return {a.x + b.x, a.y + b.y, a.z + b.z};
}


Vector2 restar(Vector2 a, Vector2 b) {

    return {a.x - b.x, a.y - b.y};
}


Vector3 restar(Vector3 a, Vector3 b) {

    return {a.x - b.x, a.y - b.y, a.z - b.z};
}


Vector2 multiplicar(Vector2 vector, double escalar) {

    return {vector.x * escalar, vector.y * escalar};
}


Vector3 multiplicar(Vector3 vector, double escalar) {

    return {vector.x * escalar, vector.y * escalar, vector.z * escalar};
}


Vector2 dividir(Vector2 vector, double escalar) {

    if (escalar == 0)
        return {0, 0};
    return {vector.x / escalar, vector.y / escalar};
}


Vector3 dividir(Vector3 vector, double escalar) {

    if (escalar == 0)
        return {0, 0, 0};
    return {vector.x / escalar, vector.y / escalar, vector.z / escalar};
}


double productoPunto(Vector2 a, Vector2 b) {

    return a.x * b.x + a.y * b.y;
}


double productoPunto(Vector3 a, Vector3 b) {

    return a.x * b.x + a.y * b.y + a.z * b.z;
}


double magnitudCuadrada(Vector2 vector) {

    return productoPunto(vector, vector);
}


double magnitudCuadrada(Vector3 vector) {

    return productoPunto(vector, vector);
}


double magnitud(Vector2 vector) {

    return std::hypot(vector.x, vector.y);
}


double magnitud(Vector3 vector) {

    return std::hypot(vector.x, vector.y, vector.z);
}


Vector2 normalizar(Vector2 vector) {

    return dividir(vector, magnitud(vector));
}


Vector3 normalizar(Vector3 vector) {

    return dividir(vector, magnitud(vector));
}


double distancia(Vector2 a, Vector2 b) {

    return magnitud(restar(a, b));
}


double distancia(Vector3 a, Vector3 b) {

    return magnitud(restar(a, b));
}


double productoCruzado(Vector2 a, Vector2 b) {

    return a.x * b.y - a.y * b.x;
}


Vector3 productoCruzado(Vector3 a, Vector3 b) {

    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}


Vector2 interpolarLineal(Vector2 a, Vector2 b, double t) {

    return sumar(multiplicar(a, 1 - t), multiplicar(b, t));
}


Vector3 interpolarLineal(Vector3 a, Vector3 b, double t) {

    return sumar(multiplicar(a, 1 - t), multiplicar(b, t));
}


double funcionArista(Vector2 a, Vector2 b, Vector2 punto) {

    // Esta forma cambia exactamente de signo al intercambiar a y b.
    return (a.x - punto.x) * (b.y - punto.y)
         - (a.y - punto.y) * (b.x - punto.x);
}


bool calcularBaricentricas(Vector2 punto, Vector2 a, Vector2 b, Vector2 c, Vector3& coordenadas) {

    coordenadas = {0, 0, 0};
    double area = funcionArista(a, b, c);
    if (area == 0 || !std::isfinite(area))
        return false;
    Vector3 pesos = {funcionArista(b, c, punto) / area,
                     funcionArista(c, a, punto) / area,
                     funcionArista(a, b, punto) / area};
    if (!std::isfinite(pesos.x) || !std::isfinite(pesos.y)
        || !std::isfinite(pesos.z))
        return false;
    coordenadas = pesos;
    return true;
}


double gradosARadianes(double grados) {

    constexpr double PI = 3.14159265358979323846;
    return grados * (PI / 180.0);
}


bool esFinito(Vector3 vector) {

    return std::isfinite(vector.x) && std::isfinite(vector.y) && std::isfinite(vector.z);
}


bool esFinito(Vector4 vector) {

    return std::isfinite(vector.x) && std::isfinite(vector.y)
        && std::isfinite(vector.z) && std::isfinite(vector.w);
}


Vector4 interpolarLineal(Vector4 a, Vector4 b, double t) {

    return {(1 - t) * a.x + t * b.x, (1 - t) * a.y + t * b.y,
            (1 - t) * a.z + t * b.z, (1 - t) * a.w + t * b.w};
}


Vector3 multiplicarComponentes(Vector3 a, Vector3 b) {

    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
