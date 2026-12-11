#include "depthbuffer.h"

namespace {

BufferProfundidad<double>& bufferCamara() {

    static BufferProfundidad<double> buffer = [] {
        BufferProfundidad<double> resultado;
        resultado.configurar(ANCHO, LARGO);
        return resultado;
    }();
    return buffer;
}

}


void limpiarProfundidad() {

    bufferCamara().limpiar();
}


double obtenerProfundidad(int x, int y) {

    return bufferCamara().leer(x, y);
}


bool probarProfundidad(int x, int y, double profundidad) {

    return bufferCamara().probar(x, y, profundidad);
}
