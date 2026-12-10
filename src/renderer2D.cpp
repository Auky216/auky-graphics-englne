#include <cmath>
#include <algorithm>

#include "renderer2D.h"
#include "framebuffer.h"
#include "config.h"
#include "math_utils.h"

using namespace std;

namespace {

bool esFinito(Vector2 punto) {
    return isfinite(punto.x) && isfinite(punto.y);
}

// Liang-Barsky: cada borde restringe el intervalo del parametro t en [0, 1].
bool recortarBorde(double direccion, double distancia, double& entrada, double& salida) {
    if (direccion == 0)
        return distancia >= 0;

    double parametro = distancia / direccion;
    if (direccion < 0)
        entrada = max(entrada, parametro);
    else
        salida = min(salida, parametro);

    return entrada <= salida;
}

bool recortarLinea(Vector2& a, Vector2& b) {
    if (!esFinito(a) || !esFinito(b)) return false;

    double deltaX = b.x - a.x;
    double deltaY = b.y - a.y;
    if (!isfinite(deltaX) || !isfinite(deltaY)) return false;

    double entrada = 0;
    double salida = 1;
    if (!recortarBorde(-deltaX, a.x, entrada, salida)
        || !recortarBorde(deltaX, ANCHO - 1.0 - a.x, entrada, salida)
        || !recortarBorde(-deltaY, a.y, entrada, salida)
        || !recortarBorde(deltaY, LARGO - 1.0 - a.y, entrada, salida))
        return false;

    Vector2 inicio = a;
    a = {clamp(inicio.x + entrada * deltaX, 0.0, ANCHO - 1.0),
         clamp(inicio.y + entrada * deltaY, 0.0, LARGO - 1.0)};
    b = {clamp(inicio.x + salida * deltaX, 0.0, ANCHO - 1.0),
         clamp(inicio.y + salida * deltaY, 0.0, LARGO - 1.0)};
    return true;
}

void pintarSegmento(Vector2 a, Vector2 b, Color color) {
    // Orden canonico para obtener el mismo resultado al invertir extremos.
    if (a.x > b.x || (a.x == b.x && a.y > b.y)) swap(a, b);
    if (!recortarLinea(a, b)) return;

    double deltaX = b.x - a.x;
    double deltaY = b.y - a.y;
    int numeroPasos = int(ceil(max(abs(deltaX), abs(deltaY))));
    if (numeroPasos == 0) {
        pintarPixel(int(round(a.x)), int(round(a.y)), color);
        return;
    }

    double incrementoX = deltaX / numeroPasos;
    double incrementoY = deltaY / numeroPasos;
    for (int i = 0; i <= numeroPasos; i++) {
        double x = a.x + i * incrementoX;
        double y = a.y + i * incrementoY;
        pintarPixel(int(round(x)), int(round(y)), color);
    }
}

// Eje y hacia abajo y area positiva: el borde superior va a la derecha,
// el izquierdo hacia arriba. Solo estos bordes incluyen muestras exactas.
bool esAristaSuperiorIzquierda(Vector2 a, Vector2 b) {
    return b.y < a.y || (b.y == a.y && b.x > a.x);
}

bool cubreMuestra(double valor, bool incluirArista) {
    return valor > 0 || (valor == 0 && incluirArista);
}

}

void pintarLineaHorizontal(int x1, int x2, int y, Color color) {
    if (y < 0 || y >= LARGO) return;
    if (x1 > x2) swap(x1, x2);
    x1 = max(x1, 0);
    x2 = min(x2, ANCHO - 1);
    for (int x = x1; x <= x2; x++) {
        pintarPixel(x, y, color);
    }
}

void pintarLineaVertical(int x, int y1, int y2, Color color) {
    if (x < 0 || x >= ANCHO) return;
    if (y1 > y2) swap(y1, y2);
    y1 = max(y1, 0);
    y2 = min(y2, LARGO - 1);
    for (int y = y1; y <= y2; y++) {
        pintarPixel(x, y, color);
    }
}

void pintarLinea(int x1, int y1, int x2, int y2, Color color) {
    pintarSegmento({double(x1), double(y1)}, {double(x2), double(y2)}, color);
}

void pintarRectangulo(int x1, int y1, int x2, int y2, Color color) {
    pintarLineaHorizontal(x1, x2, y1, color);
    pintarLineaHorizontal(x1, x2, y2, color);
    pintarLineaVertical(x1, y1, y2, color);
    pintarLineaVertical(x2, y1, y2, color);
}

void pintarRectanguloRelleno(int x1, int y1, int x2, int y2, Color color) {
    if (x1 > x2) swap(x1, x2);
    if (y1 > y2) swap(y1, y2);
    y1 = max(y1, 0);
    y2 = min(y2, LARGO - 1);
    for (int y = y1; y <= y2; y++) {
        pintarLineaHorizontal(x1, x2, y, color);
    }
}

void pintarTriangulo(Vector2 a, Vector2 b, Vector2 c, Color color) {
    pintarSegmento(a, b, color);
    pintarSegmento(b, c, color);
    pintarSegmento(c, a, color);
}

void pintarTrianguloRelleno(Vector2 a, Vector2 b, Vector2 c, Color color) {
    if (!esFinito(a) || !esFinito(b) || !esFinito(c)) return;
    double area = funcionArista(a, b, c);
    if (area == 0 || !isfinite(area)) return;
    if (area < 0) swap(b, c);

    // Recortar en double antes de convertir evita desbordamientos de int.
    double minimoX = max(0.0, ceil(min({a.x, b.x, c.x})));
    double maximoX = min(ANCHO - 1.0, floor(max({a.x, b.x, c.x})));
    double minimoY = max(0.0, ceil(min({a.y, b.y, c.y})));
    double maximoY = min(LARGO - 1.0, floor(max({a.y, b.y, c.y})));
    if (minimoX > maximoX || minimoY > maximoY) return;

    bool incluirAB = esAristaSuperiorIzquierda(a, b);
    bool incluirBC = esAristaSuperiorIzquierda(b, c);
    bool incluirCA = esAristaSuperiorIzquierda(c, a);
    for (int y = int(minimoY); y <= int(maximoY); y++) {
        for (int x = int(minimoX); x <= int(maximoX); x++) {
            Vector2 punto = {double(x), double(y)};
            if (cubreMuestra(funcionArista(a, b, punto), incluirAB)
                && cubreMuestra(funcionArista(b, c, punto), incluirBC)
                && cubreMuestra(funcionArista(c, a, punto), incluirCA)) {
                pintarPixel(x, y, color);
            }
        }
    }
}

void pintarPoligono(const vector<Vector2>& vertices, Color color) {
    if (vertices.empty()) return;
    if (vertices.size() == 1) {
        pintarSegmento(vertices[0], vertices[0], color);
        return;
    }
    for (size_t i = 1; i < vertices.size(); i++) {
        pintarSegmento(vertices[i - 1], vertices[i], color);
    }
    if (vertices.size() > 2)
        pintarSegmento(vertices.back(), vertices.front(), color);
}
