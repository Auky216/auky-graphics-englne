#ifndef RASTERIZATION_H
#define RASTERIZATION_H

#include <algorithm>
#include <cmath>
#include <limits>

#include "config.h"
#include "math_utils.h"

// Recorridos comunes a 2D y 3D; el visitante decide como escribir cada muestra.
namespace Rasterizacion {

// Eje y hacia abajo y area positiva: el borde superior va a la derecha,
// el izquierdo hacia arriba. Solo estos bordes incluyen muestras exactas.
inline bool esAristaSuperiorIzquierda(Vector2 a, Vector2 b) {

    return b.y < a.y || (b.y == a.y && b.x > a.x);
}


inline bool cubreMuestra(double valor, bool incluirArista) {

    return valor > 0 || (valor == 0 && incluirArista);
}


// DDA para extremos ya recortados a pantalla. O(longitud visible), memoria O(1).
// El parametro entregado al visitante interpola desde a hasta b en pantalla.
template <typename Visitante>
void recorrerSegmento(Vector2 a, Vector2 b, Visitante visitar) {

    double deltaX = b.x - a.x;
    double deltaY = b.y - a.y;
    int numeroPasos = int(std::ceil(std::max(std::abs(deltaX), std::abs(deltaY))));
    if (numeroPasos == 0) {
        visitar(int(std::round(a.x)), int(std::round(a.y)), 0.0);
        return;
    }
    double incrementoX = deltaX / numeroPasos;
    double incrementoY = deltaY / numeroPasos;
    for (int i = 0; i <= numeroPasos; i++) {
        double x = a.x + i * incrementoX;
        double y = a.y + i * incrementoY;
        visitar(int(std::round(x)), int(std::round(y)), double(i) / numeroPasos);
    }
}


// Muestreo en centros enteros, regla superior-izquierda, ambas orientaciones.
// O(area del bounding box recortado), memoria O(1). Pesos en el orden original a,b,c.
template <typename Visitante>
void recorrerTriangulo(Vector2 a, Vector2 b, Vector2 c, int ancho, int alto, Visitante visitar) {

    if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(b.x)
        || !std::isfinite(b.y) || !std::isfinite(c.x) || !std::isfinite(c.y))
        return;
    double area = funcionArista(a, b, c);
    if (area == 0 || !std::isfinite(area))
        return;
    bool invertido = area < 0;
    if (invertido) {
        std::swap(b, c);
        area = -area;
    }

    // Recortar en double antes de convertir evita desbordamientos de int.
    double minimoX = std::max(0.0, std::ceil(std::min({a.x, b.x, c.x})));
    double maximoX = std::min(ancho - 1.0, std::floor(std::max({a.x, b.x, c.x})));
    double minimoY = std::max(0.0, std::ceil(std::min({a.y, b.y, c.y})));
    double maximoY = std::min(alto - 1.0, std::floor(std::max({a.y, b.y, c.y})));
    if (minimoX > maximoX || minimoY > maximoY)
        return;

    bool incluirAB = esAristaSuperiorIzquierda(a, b);
    bool incluirBC = esAristaSuperiorIzquierda(b, c);
    bool incluirCA = esAristaSuperiorIzquierda(c, a);
    double incrementoAB = a.y - b.y;
    double incrementoBC = b.y - c.y;
    double incrementoCA = c.y - a.y;
    double escala = std::max({1.0, std::abs(a.x), std::abs(a.y), std::abs(b.x),
                               std::abs(b.y), std::abs(c.x), std::abs(c.y)});
    double margenError = 128 * std::numeric_limits<double>::epsilon() * escala * escala;
    for (int y = int(minimoY); y <= int(maximoY); y++) {
        Vector2 inicio = {minimoX, double(y)};
        double valorAB = funcionArista(a, b, inicio);
        double valorBC = funcionArista(b, c, inicio);
        double valorCA = funcionArista(c, a, inicio);
        for (int x = int(minimoX); x <= int(maximoX); x++) {
            Vector2 punto = {double(x), double(y)};
            // Incrementos por pixel; cerca de cero evaluar exactamente conserva las aristas compartidas.
            double aristaAB = std::abs(valorAB) <= margenError ? funcionArista(a, b, punto) : valorAB;
            double aristaBC = std::abs(valorBC) <= margenError ? funcionArista(b, c, punto) : valorBC;
            double aristaCA = std::abs(valorCA) <= margenError ? funcionArista(c, a, punto) : valorCA;
            valorAB += incrementoAB;
            valorBC += incrementoBC;
            valorCA += incrementoCA;
            if (cubreMuestra(aristaAB, incluirAB) && cubreMuestra(aristaBC, incluirBC)
                && cubreMuestra(aristaCA, incluirCA)) {
                Vector3 pesos = {aristaBC / area, aristaCA / area, aristaAB / area};
                if (invertido)
                    std::swap(pesos.y, pesos.z);
                visitar(x, y, pesos);
            }
        }
    }
}


// Interfaz original para el framebuffer RGB.
template <typename Visitante>
void recorrerTriangulo(Vector2 a, Vector2 b, Vector2 c, Visitante visitar) {

    recorrerTriangulo(a, b, c, ANCHO, LARGO, visitar);
}

}

#endif
