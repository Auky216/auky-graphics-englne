#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "depthbuffer.h"
#include "framebuffer.h"
#include "config.h"

using namespace std;

namespace {

vector<double> profundidades(ANCHO * LARGO, numeric_limits<double>::infinity());

}


void limpiarProfundidad() {

    fill(profundidades.begin(), profundidades.end(), numeric_limits<double>::infinity());
}


double obtenerProfundidad(int x, int y) {

    if (!dentroDePantalla(x, y))
        return numeric_limits<double>::infinity();
    return profundidades[y * ANCHO + x];
}


bool probarProfundidad(int x, int y, double profundidad) {

    if (!dentroDePantalla(x, y) || !isfinite(profundidad) || profundidad < 0 || profundidad > 1)
        return false;
    double& actual = profundidades[y * ANCHO + x];
    if (profundidad >= actual)
        return false;
    actual = profundidad;
    return true;
}
