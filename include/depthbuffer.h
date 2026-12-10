#ifndef DEPTHBUFFER_H
#define DEPTHBUFFER_H

// Vector unidimensional privado, mismas dimensiones que el framebuffer.
// O(ANCHO * LARGO). Limpia a infinito, permitiendo tambien el plano lejano Z=1.
void limpiarProfundidad();

// O(1). Fuera de pantalla devuelve infinito; utiliza dentroDePantalla().
double obtenerProfundidad(int x, int y);

// O(1). Menor Z es mas cercano. Compara y actualiza solo si pasa la prueba.
// Ignora coordenadas invalidas, NaN/infinito y profundidad fuera de [0,1].
bool probarProfundidad(int x, int y, double profundidad);

#endif
