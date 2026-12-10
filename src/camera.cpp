#include <algorithm>
#include <cmath>

#include "camera.h"
#include "math_utils.h"
#include "projection.h"

using namespace std;

Vector3 direccionFrontal(const Camara& camara) {

    double coseno = cos(camara.anguloVertical);
    return {sin(camara.anguloHorizontal) * coseno, sin(camara.anguloVertical),
            cos(camara.anguloHorizontal) * coseno};
}


Vector3 direccionDerecha(const Camara& camara) {

    return {cos(camara.anguloHorizontal), 0, -sin(camara.anguloHorizontal)};
}


Vector3 direccionArriba(const Camara& camara) {

    return productoCruzado(direccionFrontal(camara), direccionDerecha(camara));
}


bool crearLookAt(Vector3 posicion, Vector3 objetivo, Vector3 arriba, Matrix4& resultado) {

    if (!esFinito(posicion) || !esFinito(objetivo) || !esFinito(arriba))
        return false;
    Vector3 frontal = normalizar(restar(objetivo, posicion));
    Vector3 derecha = normalizar(productoCruzado(normalizar(arriba), frontal));
    Vector3 vertical = productoCruzado(frontal, derecha);
    if (!esFinito(frontal) || !esFinito(derecha) || !esFinito(vertical)
        || magnitud(frontal) == 0 || magnitud(derecha) == 0)
        return false;

    Matrix4 matriz = identidad4();
    Vector3 ejes[] = {derecha, vertical, frontal};
    for (int fila = 0; fila < 3; fila++) {
        matriz.elementos[fila][0] = ejes[fila].x;
        matriz.elementos[fila][1] = ejes[fila].y;
        matriz.elementos[fila][2] = ejes[fila].z;
        matriz.elementos[fila][3] = -productoPunto(ejes[fila], posicion);
        if (!isfinite(matriz.elementos[fila][3]))
            return false;
    }
    resultado = matriz;
    return true;
}


bool crearVista(const Camara& camara, Matrix4& resultado) {

    return crearLookAt(camara.posicion, sumar(camara.posicion, direccionFrontal(camara)),
                       direccionArriba(camara), resultado);
}


bool moverCamara(Camara& camara, Vector3 desplazamiento) {

    if (!esFinito(desplazamiento))
        return false;
    Vector3 cambio = sumar(multiplicar(direccionDerecha(camara), desplazamiento.x),
                          multiplicar(direccionArriba(camara), desplazamiento.y));
    cambio = sumar(cambio, multiplicar(direccionFrontal(camara), desplazamiento.z));
    Vector3 posicion = sumar(camara.posicion, cambio);
    if (!esFinito(posicion))
        return false;
    camara.posicion = posicion;
    return true;
}


bool rotarCamara(Camara& camara, double horizontal, double vertical) {

    double horizontalTotal = camara.anguloHorizontal + horizontal;
    double verticalTotal = camara.anguloVertical + vertical;
    if (!isfinite(horizontalTotal) || !isfinite(verticalTotal))
        return false;
    double pi = gradosARadianes(180);
    camara.anguloHorizontal = remainder(horizontalTotal, 2 * pi);
    camara.anguloVertical = clamp(verticalTotal, -pi / 2 + 1e-6, pi / 2 - 1e-6);
    return true;
}


bool configurarCamara(Camara& camara, double fov, double cercano, double lejano) {

    Matrix4 comprobacion;
    if (!crearPerspectiva(fov, 1, cercano, lejano, comprobacion))
        return false;
    camara.fov = fov;
    camara.cercano = cercano;
    camara.lejano = lejano;
    return true;
}
