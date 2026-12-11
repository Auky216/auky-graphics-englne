#ifndef DEPTHBUFFER_H
#define DEPTHBUFFER_H

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include "config.h"

// Buffer contiguo reutilizable: double para camara, float para ShadowMap.
// Dimensiones y almacenamiento privados. Configurar es O(ancho*alto), las pruebas O(1).
template <typename Tipo>
class BufferProfundidad {
    int ancho = 0;
    int alto = 0;
    std::vector<Tipo> profundidades;

public:
    bool configurar(int nuevoAncho, int nuevoAlto) {

        if (nuevoAncho <= 0 || nuevoAlto <= 0
            || std::size_t(nuevoAncho) > profundidades.max_size() / std::size_t(nuevoAlto))
            return false;
        profundidades.resize(std::size_t(nuevoAncho) * std::size_t(nuevoAlto));
        ancho = nuevoAncho;
        alto = nuevoAlto;
        limpiar();
        return true;
    }


    void limpiar() {

        std::fill(profundidades.begin(), profundidades.end(), std::numeric_limits<Tipo>::infinity());
    }


    int obtenerAncho() const {

        return ancho;
    }


    int obtenerAlto() const {

        return alto;
    }


    Tipo leer(int x, int y) const {

        if (!coordenadasValidas(x, y, ancho, alto))
            return std::numeric_limits<Tipo>::infinity();
        return profundidades[std::size_t(y) * ancho + x];
    }


    bool probar(int x, int y, double profundidad) {

        if (!coordenadasValidas(x, y, ancho, alto) || !std::isfinite(profundidad)
            || profundidad < 0 || profundidad > 1)
            return false;
        Tipo valor = static_cast<Tipo>(profundidad);
        Tipo& actual = profundidades[std::size_t(y) * ancho + x];
        if (valor >= actual)
            return false;
        actual = valor;
        return true;
    }
};


// Interfaz anterior de camara, compatible con el framebuffer.
// O(ANCHO * LARGO). Limpia a infinito, permitiendo tambien el plano lejano Z=1.
void limpiarProfundidad();
// O(1). Fuera de pantalla devuelve infinito.
double obtenerProfundidad(int x, int y);
// O(1). Menor Z es mas cercano. Ignora datos invalidos y Z fuera de [0,1].
bool probarProfundidad(int x, int y, double profundidad);

#endif
