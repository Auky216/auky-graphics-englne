#ifndef RENDERER3D_H
#define RENDERER3D_H

#include "color.h"
#include "mesh.h"
#include "matrix.h"

struct ConfiguracionRender3D {
    bool modoAlambre = false;
    bool descartarCaras = true;
};


// O(ANCHO * LARGO). Debe llamarse una vez antes de dibujar todos los objetos.
void iniciarFotograma(Color fondo = Colores::NEGRO);

// MVP = proyeccion * vista * modelo; clipping homogeneo y prueba de profundidad.
// O(vertices + triangulos + muestras rasterizadas), memoria O(vertices).
// Ignora triangulos con indices invalidos o datos no finitos/degenerados.
// Frente visible: area positiva en pantalla (horario al invertir Y).
void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color, const ConfiguracionRender3D& configuracion = {});

// O(longitud visible), DDA con profundidad. Extremos en coordenadas del modelo.
void renderizarSegmento(Vector3 a, Vector3 b, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color);

#endif
