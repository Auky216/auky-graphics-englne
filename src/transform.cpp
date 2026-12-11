#include <cmath>

#include "transform.h"
#include "math_utils.h"

Matrix4 matrizTraslacion(Vector3 posicion) {

    Matrix4 resultado = identidad4();
    resultado.elementos[0][3] = posicion.x;
    resultado.elementos[1][3] = posicion.y;
    resultado.elementos[2][3] = posicion.z;
    return resultado;
}


Matrix4 matrizEscalamiento(Vector3 escala) {

    Matrix4 resultado = identidad4();
    resultado.elementos[0][0] = escala.x;
    resultado.elementos[1][1] = escala.y;
    resultado.elementos[2][2] = escala.z;
    return resultado;
}


Matrix4 matrizRotacionX(double angulo) {

    Matrix4 resultado = identidad4();
    double coseno = std::cos(angulo);
    double seno = std::sin(angulo);
    resultado.elementos[1][1] = coseno;
    resultado.elementos[1][2] = -seno;
    resultado.elementos[2][1] = seno;
    resultado.elementos[2][2] = coseno;
    return resultado;
}


Matrix4 matrizRotacionY(double angulo) {

    Matrix4 resultado = identidad4();
    double coseno = std::cos(angulo);
    double seno = std::sin(angulo);
    resultado.elementos[0][0] = coseno;
    resultado.elementos[0][2] = seno;
    resultado.elementos[2][0] = -seno;
    resultado.elementos[2][2] = coseno;
    return resultado;
}


Matrix4 matrizRotacionZ(double angulo) {

    Matrix4 resultado = identidad4();
    double coseno = std::cos(angulo);
    double seno = std::sin(angulo);
    resultado.elementos[0][0] = coseno;
    resultado.elementos[0][1] = -seno;
    resultado.elementos[1][0] = seno;
    resultado.elementos[1][1] = coseno;
    return resultado;
}


Matrix4 componerTransformacion(const Transformacion& transformacion) {

    Matrix4 resultado = matrizEscalamiento(transformacion.escala);
    resultado = multiplicar(matrizRotacionX(transformacion.rotacion.x), resultado);
    resultado = multiplicar(matrizRotacionY(transformacion.rotacion.y), resultado);
    resultado = multiplicar(matrizRotacionZ(transformacion.rotacion.z), resultado);
    return multiplicar(matrizTraslacion(transformacion.posicion), resultado);
}


Vector3 transformarPunto(const Matrix4& matriz, Vector3 punto) {

    Vector4 resultado = multiplicar(matriz, Vector4{punto.x, punto.y, punto.z, 1});
    return {resultado.x, resultado.y, resultado.z};
}


Vector3 transformarDireccion(const Matrix4& matriz, Vector3 direccion) {

    Vector4 resultado = multiplicar(matriz, Vector4{direccion.x, direccion.y, direccion.z, 0});
    return {resultado.x, resultado.y, resultado.z};
}


bool crearMatrizNormal(const Matrix4& modelo, Matrix3& resultado) {

    Matrix3 lineal, inversa;
    for (int fila = 0; fila < 3; fila++) {
        for (int columna = 0; columna < 3; columna++)
            lineal.elementos[fila][columna] = modelo.elementos[fila][columna];
    }
    if (!invertir(lineal, inversa))
        return false;
    resultado = transponer(inversa);
    return true;
}


Vector3 transformarNormal(Vector3 normal, const Matrix3& matrizNormal) {

    Vector3 resultado = multiplicar(matrizNormal, normal);
    return esFinito(resultado) ? normalizar(resultado) : Vector3{0, 0, 0};
}
