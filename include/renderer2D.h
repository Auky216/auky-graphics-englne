#ifndef RENDERER2D_H
#define RENDERER2D_H

#include <vector>
#include "color.h"

// Segmentos inclusivos. Coste O(longitud visible); recorte O(1).
void pintarLineaHorizontal(int x1, int x2, int y, Color color);
void pintarLineaVertical(int x, int y1, int y2, Color color);


// Liang-Barsky seguido de DDA. Coordenadas enteras = centros de pixeles.
void pintarLinea(int x1, int y1, int x2, int y2, Color color);


// O(perimetro visible).
void pintarRectangulo(int x1, int y1, int x2, int y2, Color color);


// O(area visible).
void pintarRectanguloRelleno(int x1, int y1, int x2, int y2, Color color);


// Tres segmentos DDA. Los vertices pueden tener coordenadas fraccionarias.
void pintarTriangulo(Vector2 a, Vector2 b, Vector2 c, Color color);


// O(area del bounding box recortado). Muestreo en (x, y) y regla superior-izquierda.
// Acepta ambas orientaciones; ignora triangulos de area cero o no finita.
void pintarTrianguloRelleno(Vector2 a, Vector2 b, Vector2 c, Color color);


// Cierra el contorno. O(numero de vertices + suma de longitudes visibles).
// 0 vertices: nada; 1: punto redondeado; 2: un segmento.
void pintarPoligono(const std::vector<Vector2>& vertices, Color color);

#endif
