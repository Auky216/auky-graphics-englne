#ifndef LIGHTING_H
#define LIGHTING_H

#include "material.h"

struct LuzAmbiental {
    Color color = Colores::BLANCO;
    double intensidad = 0.6;
};

struct LuzDireccional {
    Vector3 direccion = {-1, 2, -1}; // Desde la superficie hacia la fuente, en mundo.
    Color color = Colores::BLANCO;
    double intensidad = 0.9;
};

struct ParametrosIluminacion {
    LuzAmbiental ambiental;
    LuzDireccional direccional;
};

struct IluminacionPreparada {
    Vector3 direccion;
    Vector3 ambiental;
    Vector3 directa;
};

struct MaterialPreparado {
    Vector3 ambiental;
    Vector3 difuso;
    double especular;
    double brillo;
};

struct ContribucionLuz {
    Vector3 ambiental = {0, 0, 0};
    Vector3 difusa = {0, 0, 0};
    Vector3 especular = {0, 0, 0};
};


// O(1). Color RGB -> canales flotantes [0,1]; conversion final satura y redondea.
Vector3 colorFlotante(Color color);
Color convertirColor(Vector3 color);
bool prepararIluminacion(const ParametrosIluminacion& parametros, IluminacionPreparada& resultado);
bool prepararMaterial(const Material& material, MaterialPreparado& resultado);


// O(1). Las funciones publicas normalizan sus argumentos; vectores nulos: factor cero.
double calcularLambert(Vector3 normal, Vector3 direccionLuz);
double calcularBlinnPhong(Vector3 normal, Vector3 direccionLuz, Vector3 direccionVista, double brillo);

// O(1). Camino interno: normal y direccion de la luz YA unitarias, todo en mundo.
// Solo normaliza V/H si el material utiliza especular y N.L es positivo.
ContribucionLuz calcularContribucion(const MaterialPreparado& material, Vector3 normal, Vector3 direccionVista, const IluminacionPreparada& luz);
Color aplicarIluminacion(const Material& material, Vector3 normal, Vector3 direccionLuz, Vector3 direccionVista, double visibilidad);

#endif
