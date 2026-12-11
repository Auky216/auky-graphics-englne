#ifndef CONFIG_H
#define CONFIG_H

const int ANCHO = 1000;
const int LARGO = 1000;

// Validacion compartida por framebuffer y buffers con dimensiones independientes.
inline bool coordenadasValidas(int x, int y, int ancho, int alto) {

    return x >= 0 && x < ancho && y >= 0 && y < alto;
}

#endif
