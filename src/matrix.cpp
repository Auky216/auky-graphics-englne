#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

#include "matrix.h"

using namespace std;

namespace {

// Los mismos bucles para 3x3 y 4x4; el tamano se deduce del arreglo fijo.
template <size_t N>
void crearIdentidad(double (&elementos)[N][N]) {

    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            elementos[fila][columna] = fila == columna ? 1.0 : 0.0;
        }
    }
}


template <size_t N>
void combinar(const double (&a)[N][N], const double (&b)[N][N], double (&resultado)[N][N], double signo) {

    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila][columna] = a[fila][columna] + signo * b[fila][columna];
        }
    }
}


template <size_t N>
void escalarElementos(const double (&matriz)[N][N], double escalar, double (&resultado)[N][N]) {

    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila][columna] = matriz[fila][columna] * escalar;
        }
    }
}


template <size_t N>
void multiplicarElementos(const double (&a)[N][N], const double (&b)[N][N], double (&resultado)[N][N]) {

    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila][columna] = 0;
            for (size_t k = 0; k < N; k++) {
                resultado[fila][columna] += a[fila][k] * b[k][columna];
            }
        }
    }
}


template <size_t N>
void multiplicarVector(const double (&matriz)[N][N], const double (&vector)[N], double (&resultado)[N]) {

    for (size_t fila = 0; fila < N; fila++) {
        resultado[fila] = 0;
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila] += matriz[fila][columna] * vector[columna];
        }
    }
}


template <size_t N>
void transponerElementos(const double (&matriz)[N][N], double (&resultado)[N][N]) {

    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila][columna] = matriz[columna][fila];
        }
    }
}


template <size_t N>
double calcularDeterminante(const double (&matriz)[N][N]) {

    double elementos[N][N];
    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            if (!isfinite(matriz[fila][columna]))
                return numeric_limits<double>::quiet_NaN();
            elementos[fila][columna] = matriz[fila][columna];
        }
    }

    double resultado = 1;
    for (size_t columna = 0; columna < N; columna++) {
        size_t pivote = columna;
        for (size_t fila = columna + 1; fila < N; fila++) {
            if (abs(elementos[fila][columna]) > abs(elementos[pivote][columna]))
                pivote = fila;
        }
        if (elementos[pivote][columna] == 0)
            return 0;
        if (pivote != columna) {
            swap(elementos[pivote], elementos[columna]);
            resultado = -resultado;
        }
        double valor = elementos[columna][columna];
        resultado *= valor;
        for (size_t fila = columna + 1; fila < N; fila++) {
            double factor = elementos[fila][columna] / valor;
            for (size_t k = columna + 1; k < N; k++) {
                elementos[fila][k] -= factor * elementos[columna][k];
            }
        }
    }
    return resultado;
}


template <size_t N>
bool invertirElementos(const double (&matriz)[N][N], double (&resultado)[N][N], double tolerancia) {

    if (tolerancia < 0 || !isfinite(tolerancia))
        return false;

    double elementos[N][N];
    double inversa[N][N];
    double escalas[N] = {};
    crearIdentidad(inversa);
    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            double valor = matriz[fila][columna];
            if (!isfinite(valor))
                return false;
            elementos[fila][columna] = valor;
            escalas[fila] = max(escalas[fila], abs(valor));
        }
        if (escalas[fila] == 0)
            return false;
    }

    // Elegir el mayor pivote relativo a la escala original de su fila.
    for (size_t columna = 0; columna < N; columna++) {
        size_t pivote = columna;
        for (size_t fila = columna + 1; fila < N; fila++) {
            if (abs(elementos[fila][columna]) / escalas[fila]
                > abs(elementos[pivote][columna]) / escalas[pivote])
                pivote = fila;
        }
        if (abs(elementos[pivote][columna]) / escalas[pivote] <= tolerancia)
            return false;

        swap(elementos[pivote], elementos[columna]);
        swap(inversa[pivote], inversa[columna]);
        swap(escalas[pivote], escalas[columna]);
        double valor = elementos[columna][columna];
        for (size_t k = 0; k < N; k++) {
            elementos[columna][k] /= valor;
            inversa[columna][k] /= valor;
        }
        for (size_t fila = 0; fila < N; fila++) {
            if (fila == columna)
                continue;
            double factor = elementos[fila][columna];
            for (size_t k = 0; k < N; k++) {
                elementos[fila][k] -= factor * elementos[columna][k];
                inversa[fila][k] -= factor * inversa[columna][k];
            }
        }
        for (size_t fila = 0; fila < N; fila++) {
            for (size_t k = 0; k < N; k++) {
                if (!isfinite(elementos[fila][k]) || !isfinite(inversa[fila][k]))
                    return false;
            }
        }
    }
    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            resultado[fila][columna] = inversa[fila][columna];
        }
    }
    return true;
}


template <size_t N>
bool compararElementos(const double (&a)[N][N], const double (&b)[N][N], double tolerancia) {

    if (tolerancia < 0 || !isfinite(tolerancia))
        return false;
    for (size_t fila = 0; fila < N; fila++) {
        for (size_t columna = 0; columna < N; columna++) {
            double primero = a[fila][columna];
            double segundo = b[fila][columna];
            if (!isfinite(primero) || !isfinite(segundo))
                return false;
            double escala = max({1.0, abs(primero), abs(segundo)});
            // Dividir primero evita que la resta desborde con signos opuestos.
            if (abs(primero / escala - segundo / escala) > tolerancia)
                return false;
        }
    }
    return true;
}

}


Matrix3 identidad3() {

    Matrix3 resultado;
    crearIdentidad(resultado.elementos);
    return resultado;
}


Matrix4 identidad4() {

    Matrix4 resultado;
    crearIdentidad(resultado.elementos);
    return resultado;
}


Matrix3 sumar(const Matrix3& a, const Matrix3& b) {

    Matrix3 resultado;
    combinar(a.elementos, b.elementos, resultado.elementos, 1);
    return resultado;
}


Matrix4 sumar(const Matrix4& a, const Matrix4& b) {

    Matrix4 resultado;
    combinar(a.elementos, b.elementos, resultado.elementos, 1);
    return resultado;
}


Matrix3 restar(const Matrix3& a, const Matrix3& b) {

    Matrix3 resultado;
    combinar(a.elementos, b.elementos, resultado.elementos, -1);
    return resultado;
}


Matrix4 restar(const Matrix4& a, const Matrix4& b) {

    Matrix4 resultado;
    combinar(a.elementos, b.elementos, resultado.elementos, -1);
    return resultado;
}


Matrix3 multiplicar(const Matrix3& matriz, double escalar) {

    Matrix3 resultado;
    escalarElementos(matriz.elementos, escalar, resultado.elementos);
    return resultado;
}


Matrix4 multiplicar(const Matrix4& matriz, double escalar) {

    Matrix4 resultado;
    escalarElementos(matriz.elementos, escalar, resultado.elementos);
    return resultado;
}


Matrix3 multiplicar(const Matrix3& a, const Matrix3& b) {

    Matrix3 resultado;
    multiplicarElementos(a.elementos, b.elementos, resultado.elementos);
    return resultado;
}


Matrix4 multiplicar(const Matrix4& a, const Matrix4& b) {

    Matrix4 resultado;
    multiplicarElementos(a.elementos, b.elementos, resultado.elementos);
    return resultado;
}


Matrix3 transponer(const Matrix3& matriz) {

    Matrix3 resultado;
    transponerElementos(matriz.elementos, resultado.elementos);
    return resultado;
}


Matrix4 transponer(const Matrix4& matriz) {

    Matrix4 resultado;
    transponerElementos(matriz.elementos, resultado.elementos);
    return resultado;
}


Vector3 multiplicar(const Matrix3& matriz, Vector3 vector) {

    double componentes[] = {vector.x, vector.y, vector.z};
    double resultado[3];
    multiplicarVector(matriz.elementos, componentes, resultado);
    return {resultado[0], resultado[1], resultado[2]};
}


Vector4 multiplicar(const Matrix4& matriz, Vector4 vector) {

    double componentes[] = {vector.x, vector.y, vector.z, vector.w};
    double resultado[4];
    multiplicarVector(matriz.elementos, componentes, resultado);
    return {resultado[0], resultado[1], resultado[2], resultado[3]};
}


double determinante(const Matrix3& matriz) {

    return calcularDeterminante(matriz.elementos);
}


double determinante(const Matrix4& matriz) {

    return calcularDeterminante(matriz.elementos);
}


bool invertir(const Matrix3& matriz, Matrix3& resultado, double tolerancia) {

    return invertirElementos(matriz.elementos, resultado.elementos, tolerancia);
}


bool invertir(const Matrix4& matriz, Matrix4& resultado, double tolerancia) {

    return invertirElementos(matriz.elementos, resultado.elementos, tolerancia);
}


bool aproximadamenteIguales(const Matrix3& a, const Matrix3& b, double tolerancia) {

    return compararElementos(a.elementos, b.elementos, tolerancia);
}


bool aproximadamenteIguales(const Matrix4& a, const Matrix4& b, double tolerancia) {

    return compararElementos(a.elementos, b.elementos, tolerancia);
}
