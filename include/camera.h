#ifndef CAMERA_H
#define CAMERA_H

#include "matrix.h"

struct Camara {
    Vector3 posicion = {0, 0, 0};
    double anguloHorizontal = 0; // yaw, radianes; positivo gira hacia +X.
    double anguloVertical = 0;   // pitch, radianes; positivo mira hacia +Y.
    double fov = 1.0471975511965976; // 60 grados, vertical.
    double cercano = 0.1;
    double lejano = 100;
};


// O(1). Base ortonormal derivada de yaw/pitch, sin duplicar estado almacenado.
Vector3 direccionFrontal(const Camara& camara);
Vector3 direccionDerecha(const Camara& camara);
Vector3 direccionArriba(const Camara& camara);


// O(1). LookAt zurdo. Rechaza datos no finitos, origen=objetivo y arriba paralelo.
// En caso de fallo la matriz de salida no cambia.
bool crearLookAt(Vector3 posicion, Vector3 objetivo, Vector3 arriba, Matrix4& resultado);
bool crearVista(const Camara& camara, Matrix4& resultado);


// O(1). Desplazamiento local: X derecha, Y arriba, Z frontal, incluida la inclinacion.
// false ante datos no finitos; no cambia la camara en caso de fallo.
bool moverCamara(Camara& camara, Vector3 desplazamiento);
// Normaliza yaw y limita pitch a +/- (PI/2 - 1e-6), evitando los polos.
bool rotarCamara(Camara& camara, double horizontal, double vertical);
bool configurarCamara(Camara& camara, double fov, double cercano, double lejano);

#endif
