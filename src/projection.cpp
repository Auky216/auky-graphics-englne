#include <cmath>

#include "projection.h"
#include "math_utils.h"
#include "config.h"

using namespace std;

namespace {

bool profundidadValida(double cercano, double lejano) {

    return isfinite(cercano) && isfinite(lejano) && cercano > 0 && lejano > cercano;
}


bool matrizFinita(const Matrix4& matriz) {

    for (const auto& fila : matriz.elementos) {
        for (double valor : fila) {
            if (!isfinite(valor))
                return false;
        }
    }
    return true;
}

}


bool crearPerspectiva(double fov, double aspecto, double cercano, double lejano, Matrix4& resultado) {

    if (!profundidadValida(cercano, lejano) || !isfinite(fov) || !isfinite(aspecto)
        || fov <= 0 || fov >= gradosARadianes(180) || aspecto <= 0)
        return false;

    Matrix4 matriz;
    double escala = 1 / tan(fov / 2);
    matriz.elementos[0][0] = escala / aspecto;
    matriz.elementos[1][1] = escala;
    matriz.elementos[2][2] = lejano / (lejano - cercano);
    matriz.elementos[2][3] = -cercano * matriz.elementos[2][2];
    matriz.elementos[3][2] = 1;
    if (!matrizFinita(matriz) || matriz.elementos[0][0] <= 0 || escala <= 0)
        return false;
    resultado = matriz;
    return true;
}


bool crearOrtografica(double ancho, double alto, double cercano, double lejano, Matrix4& resultado) {

    if (!profundidadValida(cercano, lejano) || !isfinite(ancho) || !isfinite(alto)
        || ancho <= 0 || alto <= 0)
        return false;

    Matrix4 matriz;
    matriz.elementos[0][0] = 2 / ancho;
    matriz.elementos[1][1] = 2 / alto;
    matriz.elementos[2][2] = 1 / (lejano - cercano);
    matriz.elementos[2][3] = -cercano / (lejano - cercano);
    matriz.elementos[3][3] = 1;
    if (!matrizFinita(matriz))
        return false;
    resultado = matriz;
    return true;
}


bool dividirPerspectiva(Vector4 posicion, Vector3& normalizada, double& inversoW) {

    if (!esFinito(posicion) || posicion.w <= 0)
        return false;
    double inverso = 1 / posicion.w;
    Vector3 punto = {posicion.x * inverso, posicion.y * inverso, posicion.z * inverso};
    if (!esFinito(punto) || !isfinite(inverso))
        return false;
    normalizada = punto;
    inversoW = inverso;
    return true;
}


bool transformarViewport(Vector3 normalizada, Vector3& pantalla) {

    return transformarViewport(normalizada, ANCHO, LARGO, pantalla);
}


bool transformarViewport(Vector3 normalizada, int ancho, int alto, Vector3& pantalla) {

    if (ancho <= 0 || alto <= 0)
        return false;
    Vector3 punto = {(normalizada.x + 1) * (ancho - 1) / 2.0,
                     (1 - normalizada.y) * (alto - 1) / 2.0, normalizada.z};
    if (!esFinito(punto))
        return false;
    pantalla = punto;
    return true;
}
