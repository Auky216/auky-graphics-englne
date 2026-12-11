#ifndef PROJECTION_H
#define PROJECTION_H

#include "type.h"

// Sistema zurdo, +Z delante. Vectores columna, NDC: X/Y en [-1,1], Z en [0,1].
// FOV vertical en radianes, aspecto = ancho/alto; 0 < cercano < lejano.
// O(1). false ante parametros invalidos/no representables; resultado sin modificar.
bool crearPerspectiva(double fov, double aspecto, double cercano, double lejano, Matrix4& resultado);
bool crearOrtografica(double ancho, double alto, double cercano, double lejano, Matrix4& resultado);


// O(1). Requiere w positivo y valores finitos. Conserva 1/w para atributos futuros.
// No realiza clipping; en caso de fallo, no modifica las salidas.
bool dividirPerspectiva(Vector4 posicion, Vector3& normalizada, double& inversoW);

// O(1). NDC -> centros de pixeles [0, ANCHO-1], [0, LARGO-1]. Invierte Y.
// Z no cambia. Admite NDC exteriores, pero rechaza resultados no finitos.
bool transformarViewport(Vector3 normalizada, Vector3& pantalla);
bool transformarViewport(Vector3 normalizada, int ancho, int alto, Vector3& pantalla);

#endif
