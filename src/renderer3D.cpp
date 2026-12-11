#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <tuple>
#include <vector>

#include "renderer3D.h"
#include "shadowmap.h"
#include "projection.h"
#include "clipping.h"
#include "framebuffer.h"
#include "rasterization.h"
#include "geometry.h"
#include "transform.h"
#include "camera.h"

using namespace std;
using RelojRender = chrono::steady_clock;

namespace {

struct VerticePantalla {
    Vector3 posicion;
    double inversoW;
    Vector3 mundoSobreW;
    Vector3 normalSobreW;
    Vector3 ambientalSobreW;
    Vector3 difusaSobreW;
    Vector3 especularSobreW;
};

struct MuestraCara {
    int x, y;
    Vector3 pesos;
    double inversoW;
    bool reemplazar;
};

// Un solo hilo. La capacidad se conserva entre objetos/fotogramas; no hay malloc por triangulo.
vector<VerticeClip> verticesTemporales;
vector<MuestraCara> muestrasTemporales;


double transcurrido(RelojRender::time_point inicio) {

    return chrono::duration<double, milli>(RelojRender::now() - inicio).count();
}


bool proyectarVertice(const VerticeClip& vertice, int ancho, int alto, VerticePantalla& resultado) {

    Vector3 normalizada;
    double inversoW;
    if (!dividirPerspectiva(vertice.posicion, normalizada, inversoW))
        return false;
    // El clipping ya limito el volumen; saturar residuos de redondeo en sus bordes.
    normalizada.x = clamp(normalizada.x, -1.0, 1.0);
    normalizada.y = clamp(normalizada.y, -1.0, 1.0);
    normalizada.z = clamp(normalizada.z, 0.0, 1.0);
    Vector3 pantalla;
    if (!transformarViewport(normalizada, ancho, alto, pantalla))
        return false;
    resultado = {pantalla, inversoW, multiplicar(vertice.atributo, inversoW),
        multiplicar(vertice.normal, inversoW), multiplicar(vertice.ambiental, inversoW),
        multiplicar(vertice.difusa, inversoW), multiplicar(vertice.especular, inversoW)};
    return esFinito(resultado.mundoSobreW) && esFinito(resultado.normalSobreW);
}


void escribirColor(int x, int y, Color color, bool reemplazar) {

    Color actual = obtenerPixel(x, y);
    // Desempate determinista para superficies exactamente coplanares: menor RGB.
    // No usar epsilon: una comparacion aproximada puede dejar de ser transitiva.
    if (reemplazar || tie(color.rojo, color.verde, color.azul) < tie(actual.rojo, actual.verde, actual.azul))
        pintarPixel(x, y, color);
}


void pintarFragmento(int x, int y, double profundidad, Color color) {

    bool reemplazar = probarProfundidad(x, y, profundidad);
    if (reemplazar || (dentroDePantalla(x, y) && isfinite(profundidad)
        && profundidad == obtenerProfundidad(x, y)))
        escribirColor(x, y, color, reemplazar);
}


void pintarArista(VerticePantalla a, VerticePantalla b, Color color) {

    if (tie(a.posicion.x, a.posicion.y) > tie(b.posicion.x, b.posicion.y))
        swap(a, b);
    Rasterizacion::recorrerSegmento({a.posicion.x, a.posicion.y}, {b.posicion.x, b.posicion.y},
        [a, b, color](int x, int y, double parametro) {
            double profundidad = (1 - parametro) * a.posicion.z + parametro * b.posicion.z;
            pintarFragmento(x, y, profundidad, color);
        });
}


Color sombrearMuestra(const VerticePantalla& a, const VerticePantalla& b, const VerticePantalla& c, const MuestraCara& muestra, const Material& material, const MaterialPreparado& preparado, const IluminacionPreparada& luz, const ConfiguracionRender3D& configuracion) {

    if (configuracion.depuracion == VistaDepuracion::Profundidad) {
        double z = obtenerProfundidad(muestra.x, muestra.y);
        return convertirColor({z, z, z});
    }
    if (configuracion.sombreado == ModoSombreado::SinIluminacion
        && configuracion.depuracion == VistaDepuracion::Ninguna)
        return material.colorBase;
    Vector3 pesos = muestra.pesos;
    double inverso = muestra.inversoW;
    bool porFragmento = configuracion.sombreado == ModoSombreado::Phong
        || configuracion.sombreado == ModoSombreado::SinIluminacion;
    Vector3 mundo = {0, 0, 0}, normal = {0, 0, 0};
    if (porFragmento || configuracion.depuracion == VistaDepuracion::Normales)
        normal = normalizar(interpolarPerspectiva(a.normalSobreW, b.normalSobreW, c.normalSobreW, pesos, inverso));
    if (configuracion.depuracion == VistaDepuracion::Normales)
        return convertirColor(multiplicar(sumar(normal, Vector3{1, 1, 1}), 0.5));

    ContribucionLuz contribucion;
    if (porFragmento) {
        mundo = interpolarPerspectiva(a.mundoSobreW, b.mundoSobreW, c.mundoSobreW, pesos, inverso);
        contribucion = calcularContribucion(preparado, normal, restar(configuracion.posicionCamara, mundo), luz);
    } else {
        contribucion.ambiental = interpolarPerspectiva(a.ambientalSobreW, b.ambientalSobreW, c.ambientalSobreW, pesos, inverso);
        contribucion.difusa = interpolarPerspectiva(a.difusaSobreW, b.difusaSobreW, c.difusaSobreW, pesos, inverso);
        contribucion.especular = interpolarPerspectiva(a.especularSobreW, b.especularSobreW, c.especularSobreW, pesos, inverso);
    }
    double visibilidad = 1;
    bool directa = magnitudCuadrada(contribucion.difusa) > 0 || magnitudCuadrada(contribucion.especular) > 0;
    if (configuracion.sombras && configuracion.recibeSombras
        && (directa || configuracion.depuracion == VistaDepuracion::Visibilidad)) {
        if (!porFragmento) {
            mundo = interpolarPerspectiva(a.mundoSobreW, b.mundoSobreW, c.mundoSobreW, pesos, inverso);
            normal = configuracion.sombreado == ModoSombreado::Flat
                ? dividir(a.normalSobreW, a.inversoW)
                : normalizar(interpolarPerspectiva(a.normalSobreW, b.normalSobreW, c.normalSobreW, pesos, inverso));
        }
        visibilidad = consultarShadowMap(*configuracion.sombras, mundo, max(0.0, productoPunto(normal, luz.direccion)));
        if (configuracion.estadisticas)
            configuracion.estadisticas->consultasSombra++;
    }
    if (configuracion.depuracion == VistaDepuracion::Visibilidad)
        return convertirColor({visibilidad, visibilidad, visibilidad});
    if (configuracion.depuracion == VistaDepuracion::Difusa)
        return convertirColor(multiplicar(contribucion.difusa, visibilidad));
    if (configuracion.depuracion == VistaDepuracion::Especular)
        return convertirColor(multiplicar(contribucion.especular, visibilidad));
    // Las sombras solo reducen la luz directa; conservan la ambiental.
    return convertirColor(sumar(contribucion.ambiental,
        multiplicar(sumar(contribucion.difusa, contribucion.especular), visibilidad)));
}


void pintarCara(const VerticePantalla& a, const VerticePantalla& b, const VerticePantalla& c, const Material& material, const MaterialPreparado& preparado, const IluminacionPreparada& luz, const ConfiguracionRender3D& configuracion) {

    auto inicio = RelojRender::now();
    muestrasTemporales.clear();
    Rasterizacion::recorrerTriangulo({a.posicion.x, a.posicion.y}, {b.posicion.x, b.posicion.y},
        {c.posicion.x, c.posicion.y}, [&](int x, int y, Vector3 pesos) {
            // Z NDC es afin en pantalla: NO dividirlo otra vez por la suma de 1/w.
            double profundidad = clamp(pesos.x * a.posicion.z + pesos.y * b.posicion.z + pesos.z * c.posicion.z, 0.0, 1.0);
            bool reemplazar = probarProfundidad(x, y, profundidad);
            if (!reemplazar && profundidad != obtenerProfundidad(x, y))
                return;
            double inversoW = pesos.x * a.inversoW + pesos.y * b.inversoW + pesos.z * c.inversoW;
            if (inversoW > 0 && isfinite(inversoW))
                muestrasTemporales.push_back({x, y, pesos, inversoW, reemplazar});
        });
    if (configuracion.estadisticas)
        configuracion.estadisticas->rasterizacionMs += transcurrido(inicio);
    inicio = RelojRender::now();
    for (const MuestraCara& muestra : muestrasTemporales) {
        Color color = sombrearMuestra(a, b, c, muestra, material, preparado, luz, configuracion);
        escribirColor(muestra.x, muestra.y, color, muestra.reemplazar);
    }
    if (configuracion.estadisticas) {
        configuracion.estadisticas->iluminacionMs += transcurrido(inicio);
        configuracion.estadisticas->fragmentos += muestrasTemporales.size();
    }
}

}


Vector3 interpolarPerspectiva(Vector3 aSobreW, Vector3 bSobreW, Vector3 cSobreW, Vector3 pesos, double inversoW) {

    if (!isfinite(inversoW) || inversoW <= 0)
        return {0, 0, 0};
    return dividir(sumar(sumar(multiplicar(aSobreW, pesos.x), multiplicar(bSobreW, pesos.y)),
                         multiplicar(cSobreW, pesos.z)), inversoW);
}


void iniciarFotograma(Color fondo) {

    limpiarPantalla(fondo);
    limpiarProfundidad();
}


void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color, const ConfiguracionRender3D& configuracion) {

    Material material;
    material.colorBase = color;
    renderizarMalla(malla, modelo, vista, proyeccion, material, configuracion);
}


void renderizarMalla(const Malla& malla, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, const Material& material, const ConfiguracionRender3D& configuracion) {

    auto inicio = RelojRender::now();
    MaterialPreparado preparado;
    IluminacionPreparada luz;
    if (!prepararMaterial(material, preparado) || !prepararIluminacion(configuracion.iluminacion, luz))
        return;
    bool requiereNormal = configuracion.sombreado != ModoSombreado::SinIluminacion
        || (configuracion.depuracion != VistaDepuracion::Ninguna && configuracion.depuracion != VistaDepuracion::Profundidad);
    Matrix3 matrizNormal;
    if (requiereNormal && !crearMatrizNormal(modelo, matrizNormal))
        return;
    Matrix4 matriz = multiplicar(proyeccion, multiplicar(vista, modelo));
    verticesTemporales.resize(malla.vertices.size());
    for (size_t i = 0; i < malla.vertices.size(); i++) {
        Vector3 punto = malla.vertices[i].posicion;
        VerticeClip vertice = {multiplicar(matriz, Vector4{punto.x, punto.y, punto.z, 1}), transformarPunto(modelo, punto)};
        if (requiereNormal)
            vertice.normal = transformarNormal(malla.vertices[i].normal, matrizNormal);
        verticesTemporales[i] = vertice;
    }
    if (configuracion.estadisticas)
        configuracion.estadisticas->transformacionMs += transcurrido(inicio);

    if (configuracion.sombreado == ModoSombreado::Gouraud && !malla.normalesPorCara) {
        auto inicioLuz = RelojRender::now();
        for (VerticeClip& vertice : verticesTemporales) {
            if (magnitudCuadrada(vertice.normal) == 0)
                continue;
            ContribucionLuz contribucion = calcularContribucion(preparado, vertice.normal,
                restar(configuracion.posicionCamara, vertice.atributo), luz);
            vertice.ambiental = contribucion.ambiental;
            vertice.difusa = contribucion.difusa;
            vertice.especular = contribucion.especular;
        }
        if (configuracion.estadisticas)
            configuracion.estadisticas->iluminacionMs += transcurrido(inicioLuz);
    }

    for (size_t cara = 0; cara < malla.triangulos.size(); cara++) {
        inicio = RelojRender::now();
        const auto& indices = malla.triangulos[cara].indices;
        if (indices[0] >= verticesTemporales.size() || indices[1] >= verticesTemporales.size() || indices[2] >= verticesTemporales.size())
            continue;
        array<VerticeClip, 3> originales = {verticesTemporales[indices[0]], verticesTemporales[indices[1]], verticesTemporales[indices[2]]};
        double tiempoLuz = 0;
        if (requiereNormal) {
            Vector3 normalLocal = cara < malla.normalesCaras.size() ? malla.normalesCaras[cara]
                : calcularNormalCara(malla.vertices[indices[0]].posicion, malla.vertices[indices[1]].posicion, malla.vertices[indices[2]].posicion);
            Vector3 normalCara = transformarNormal(normalLocal, matrizNormal);
            Vector3 centro = dividir(sumar(sumar(originales[0].atributo, originales[1].atributo), originales[2].atributo), 3);
            auto inicioLuz = RelojRender::now();
            ContribucionLuz plana;
            if (configuracion.sombreado == ModoSombreado::Flat)
                plana = calcularContribucion(preparado, normalCara, restar(configuracion.posicionCamara, centro), luz);
            for (VerticeClip& vertice : originales) {
                bool porCara = malla.normalesPorCara || configuracion.sombreado == ModoSombreado::Flat
                    || magnitudCuadrada(vertice.normal) == 0;
                if (porCara)
                    vertice.normal = normalCara;
                if (configuracion.sombreado == ModoSombreado::Flat
                    || (configuracion.sombreado == ModoSombreado::Gouraud && porCara)) {
                    ContribucionLuz contribucion = configuracion.sombreado == ModoSombreado::Flat ? plana
                        : calcularContribucion(preparado, vertice.normal, restar(configuracion.posicionCamara, vertice.atributo), luz);
                    vertice.ambiental = contribucion.ambiental;
                    vertice.difusa = contribucion.difusa;
                    vertice.especular = contribucion.especular;
                }
            }
            tiempoLuz = transcurrido(inicioLuz);
            if (configuracion.estadisticas)
                configuracion.estadisticas->iluminacionMs += tiempoLuz;
        }
        PoligonoClip poligono = recortarTrianguloFijo(originales[0], originales[1], originales[2]);
        array<VerticePantalla, 12> pantalla;
        size_t cantidad = poligono.cantidad;
        for (size_t i = 0; i < cantidad; i++) {
            if (!proyectarVertice(poligono.vertices[i], ANCHO, LARGO, pantalla[i])) {
                cantidad = 0;
                break;
            }
        }
        double area = 0;
        for (size_t i = 1; i + 1 < cantidad && area == 0; i++) {
            area = funcionArista({pantalla[0].posicion.x, pantalla[0].posicion.y},
                                 {pantalla[i].posicion.x, pantalla[i].posicion.y},
                                 {pantalla[i + 1].posicion.x, pantalla[i + 1].posicion.y});
        }
        if (configuracion.estadisticas)
            configuracion.estadisticas->transformacionMs += transcurrido(inicio) - tiempoLuz;
        if (!isfinite(area) || area == 0 || (configuracion.descartarCaras && area < 0))
            continue;
        if (configuracion.modoAlambre) {
            // Contorno del poligono recortado; no agregar diagonales del abanico.
            for (size_t i = 0; i < cantidad; i++)
                pintarArista(pantalla[i], pantalla[(i + 1) % cantidad], material.colorBase);
        } else {
            for (size_t i = 1; i + 1 < cantidad; i++)
                pintarCara(pantalla[0], pantalla[i], pantalla[i + 1], material, preparado, luz, configuracion);
        }
    }
}


void renderizarSegmento(Vector3 a, Vector3 b, const Matrix4& modelo, const Matrix4& vista, const Matrix4& proyeccion, Color color) {

    Matrix4 matriz = multiplicar(proyeccion, multiplicar(vista, modelo));
    VerticeClip inicio = {multiplicar(matriz, Vector4{a.x, a.y, a.z, 1}), a};
    VerticeClip fin = {multiplicar(matriz, Vector4{b.x, b.y, b.z, 1}), b};
    if (!recortarSegmento(inicio, fin))
        return;
    VerticePantalla primero, segundo;
    if (proyectarVertice(inicio, ANCHO, LARGO, primero) && proyectarVertice(fin, ANCHO, LARGO, segundo))
        pintarArista(primero, segundo, color);
}


void renderizarProfundidad(const Malla& malla, const Matrix4& modelo, const Matrix4& luzVP, BufferProfundidad<float>& profundidad) {

    Matrix4 matriz = multiplicar(luzVP, modelo);
    verticesTemporales.resize(malla.vertices.size());
    for (size_t i = 0; i < malla.vertices.size(); i++) {
        Vector3 punto = malla.vertices[i].posicion;
        verticesTemporales[i] = {multiplicar(matriz, Vector4{punto.x, punto.y, punto.z, 1})};
    }
    int ancho = profundidad.obtenerAncho(), alto = profundidad.obtenerAlto();
    for (const Triangulo& triangulo : malla.triangulos) {
        const auto& indices = triangulo.indices;
        if (indices[0] >= verticesTemporales.size() || indices[1] >= verticesTemporales.size() || indices[2] >= verticesTemporales.size())
            continue;
        PoligonoClip poligono = recortarTrianguloFijo(verticesTemporales[indices[0]], verticesTemporales[indices[1]], verticesTemporales[indices[2]]);
        array<VerticePantalla, 12> pantalla;
        size_t cantidad = poligono.cantidad;
        for (size_t i = 0; i < cantidad; i++) {
            if (!proyectarVertice(poligono.vertices[i], ancho, alto, pantalla[i])) {
                cantidad = 0;
                break;
            }
        }
        for (size_t i = 1; i + 1 < cantidad; i++) {
            const auto& a = pantalla[0].posicion;
            const auto& b = pantalla[i].posicion;
            const auto& c = pantalla[i + 1].posicion;
            Rasterizacion::recorrerTriangulo({a.x, a.y}, {b.x, b.y}, {c.x, c.y}, ancho, alto,
                [&](int x, int y, Vector3 pesos) {
                    profundidad.probar(x, y, clamp(pesos.x * a.z + pesos.y * b.z + pesos.z * c.z, 0.0, 1.0));
                });
        }
    }
}


bool renderizarEscena(const vector<ObjetoRender>& objetos, const Camara& camara, ShadowMap* sombras, const ConfiguracionRender3D& configuracion, EstadisticasRender& estadisticas) {

    auto inicio = RelojRender::now();
    estadisticas = {};
    Matrix4 vista, proyeccion;
    if (!crearVista(camara, vista) || !crearPerspectiva(camara.fov, double(ANCHO) / LARGO, camara.cercano, camara.lejano, proyeccion))
        return false;
    ConfiguracionRender3D ajustes = configuracion;
    ajustes.posicionCamara = camara.posicion;
    ajustes.estadisticas = &estadisticas;
    ajustes.sombras = nullptr;
    if (sombras && !ajustes.modoAlambre && ajustes.depuracion != VistaDepuracion::Normales
        && ajustes.depuracion != VistaDepuracion::Profundidad
        && (ajustes.sombreado != ModoSombreado::SinIluminacion || ajustes.depuracion == VistaDepuracion::Visibilidad)) {
        auto inicioSombra = RelojRender::now();
        size_t anteriores = sombras->generaciones;
        if (!actualizarShadowMap(*sombras, objetos, ajustes.iluminacion.direccional))
            return false;
        estadisticas.sombraRegenerada = sombras->generaciones != anteriores;
        estadisticas.sombraMs = transcurrido(inicioSombra);
        ajustes.sombras = sombras;
    }
    iniciarFotograma();
    for (const ObjetoRender& objeto : objetos) {
        if (!objeto.malla)
            continue;
        ajustes.recibeSombras = objeto.recibeSombras;
        renderizarMalla(*objeto.malla, objeto.modelo, vista, proyeccion, objeto.material, ajustes);
    }
    estadisticas.totalMs = transcurrido(inicio);
    return true;
}
