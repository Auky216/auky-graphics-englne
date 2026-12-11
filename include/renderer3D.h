#ifndef RENDERER3D_H
#define RENDERER3D_H

#include "lighting.h"
#include "mesh.h"
#include "matrix.h"
#include "depthbuffer.h"

struct ShadowMap;
struct Camara;

enum class ModoSombreado { SinIluminacion, Flat, Gouraud, Phong };
enum class VistaDepuracion { Ninguna, Normales, Profundidad, Visibilidad, Difusa, Especular };

struct EstadisticasRender {
    double sombraMs = 0;
    double transformacionMs = 0;
    double rasterizacionMs = 0;
    double iluminacionMs = 0;
    double totalMs = 0;
    std::size_t fragmentos = 0;
    std::size_t consultasSombra = 0;
    bool sombraRegenerada = false;
};

struct ConfiguracionRender3D {
    bool modoAlambre = false;
    bool descartarCaras = true;
    ModoSombreado sombreado = ModoSombreado::SinIluminacion;
    VistaDepuracion depuracion = VistaDepuracion::Ninguna;
    ParametrosIluminacion iluminacion;
    Vector3 posicionCamara = {0, 0, 0};
    const ShadowMap* sombras = nullptr;
    bool recibeSombras = true;
    EstadisticasRender* estadisticas = nullptr;
};

// Referencias no propietarias: las mallas deben vivir durante todo el renderizado.
struct ObjetoRender {
    const Malla* malla = nullptr;
    Matrix4 modelo = identidad4();
    Material material;
    bool proyectaSombras = true;
    bool recibeSombras = true;
};


// O(ANCHO * LARGO). Debe llamarse una vez antes de dibujar todos los objetos.
void iniciarFotograma(Color fondo = Colores::NEGRO);

// MVP = proyeccion * vista * modelo; clipping homogeneo y prueba de profundidad.
// O(vertices + triangulos + muestras rasterizadas), memoria reutilizable O(vertices + muestras de una cara).
// Frente visible: area positiva en pantalla (horario al invertir Y).
// Normales singulares: omite la malla iluminada. Sin iluminacion sigue funcionando.
void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color, const ConfiguracionRender3D& configuracion = {});
void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, const Material& material, const ConfiguracionRender3D& configuracion = {});

// O(longitud visible), DDA con profundidad. Extremos en coordenadas del modelo.
void renderizarSegmento(Vector3 a, Vector3 b, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color);

// Pasada solo profundidad. Mismo clipping/rasterizador, ambas caras (incluye planos delgados).
void renderizarProfundidad(const Malla& malla, const Matrix4& modelo, const Matrix4& luzVP, BufferProfundidad<float>& profundidad);

// Fotograma completo, incluida actualizacion condicional de sombras. Sin escribir PPM.
// Las mediciones por etapa usan chrono por objeto/cara, nunca por pixel.
bool renderizarEscena(const std::vector<ObjetoRender>& objetos, const Camara& camara, ShadowMap* sombras, const ConfiguracionRender3D& configuracion, EstadisticasRender& estadisticas);

// Interpolacion generica corregida por perspectiva. O(1), cero si denominador invalido.
Vector3 interpolarPerspectiva(Vector3 aSobreW, Vector3 bSobreW, Vector3 cSobreW, Vector3 pesos, double inversoW);

#endif
