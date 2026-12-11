#ifndef MATERIAL_H
#define MATERIAL_H

#include <cmath>
#include "color.h"

// Coeficientes en [0,1], brillo >= 1. Sin texturas: el color base es independiente.
struct Material {
    Color colorBase = Colores::BLANCO;
    double ambiental = 0.3;
    double difuso = 0.8;
    double especular = 0.3;
    double brillo = 32;
};


inline bool colorValido(Color color) {

    return color.rojo >= 0 && color.rojo <= 255 && color.verde >= 0 && color.verde <= 255
        && color.azul >= 0 && color.azul <= 255;
}


// O(1). No modifica ni satura parametros invalidos.
inline bool validarMaterial(const Material& material) {

    return colorValido(material.colorBase) && std::isfinite(material.ambiental)
        && material.ambiental >= 0 && material.ambiental <= 1 && std::isfinite(material.difuso)
        && material.difuso >= 0 && material.difuso <= 1 && std::isfinite(material.especular)
        && material.especular >= 0 && material.especular <= 1
        && std::isfinite(material.brillo) && material.brillo >= 1;
}

#endif
