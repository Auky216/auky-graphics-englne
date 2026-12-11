#ifndef SHADOWMAP_H
#define SHADOWMAP_H

#include <ostream>
#include "renderer3D.h"

// Calidad = radio del kernel: 0 -> 1 muestra, 1 -> 3x3, 2 -> 5x5.
enum class CalidadSombras { Basica = 0, Media = 1, Alta = 2 };

struct ShadowMap {
    BufferProfundidad<float> profundidad;
    Matrix4 vista = identidad4();
    Matrix4 proyeccion = identidad4();
    Matrix4 luzVP = identidad4();
    double margen = 0.6;
    double biasMinimo = 0.0002;
    double biasPendiente = 0.001;
    CalidadSombras calidad = CalidadSombras::Media;
    bool necesitaRegenerarse = true;
    bool valido = false;
    bool limitesFijos = false;
    Vector3 minimo = {-8, -2, -6};
    Vector3 maximo = {8, 5, 16};
    std::size_t generaciones = 0;
    // Instantaneas exactas, reutilizadas; excluyen camara, materiales y calidad PCF.
    std::vector<double> estadoAnterior;
    std::vector<double> estadoActual;

    ShadowMap();
};


// Dimensiones independientes, incluidas 512/1024/2048. Cambiar resolucion invalida el mapa.
bool configurarShadowMap(ShadowMap& mapa, int ancho, int alto);
void invalidarShadowMap(ShadowMap& mapa);

// O(vertices + indices) si el cache sigue valido; de lo contrario agrega la pasada de profundidad.
// Ajusta volumen al conjunto de emisores/receptores, independiente de la camara.
bool actualizarShadowMap(ShadowMap& mapa, const std::vector<ObjetoRender>& objetos, const LuzDireccional& luz);

// O(1/9/25). PCF compara cada profundidad ANTES de promediar. Fuera del mapa: iluminado.
// lambert = max(0,N.L) con N y L unitarios, para el bias dependiente de pendiente.
double consultarShadowMap(const ShadowMap& mapa, Vector3 posicionMundo, double lambert);

// PPM independiente del framebuffer, profundidad normalizada en grises; infinito = blanco.
void exportarShadowMap(const ShadowMap& mapa, std::ostream& salida);

#endif
