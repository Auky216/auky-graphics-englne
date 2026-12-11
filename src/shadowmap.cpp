#include <algorithm>
#include <cmath>
#include <limits>

#include "shadowmap.h"
#include "camera.h"
#include "projection.h"
#include "transform.h"
#include "math_utils.h"

using namespace std;

namespace {

void agregarEstado(vector<double>& estado, Vector3 punto) {

    estado.push_back(punto.x);
    estado.push_back(punto.y);
    estado.push_back(punto.z);
}


void extenderLimites(Vector3 punto, Vector3& minimo, Vector3& maximo) {

    minimo = {min(minimo.x, punto.x), min(minimo.y, punto.y), min(minimo.z, punto.z)};
    maximo = {max(maximo.x, punto.x), max(maximo.y, punto.y), max(maximo.z, punto.z)};
}


bool ajustarVolumen(ShadowMap& mapa, Vector3 minimo, Vector3 maximo, Vector3 direccion) {

    Vector3 centro = multiplicar(sumar(minimo, maximo), 0.5);
    double radio = magnitud(restar(maximo, minimo)) / 2;
    if (!esFinito(centro) || !isfinite(radio) || radio <= 0)
        return false;
    // Alejar el ojo garantiza near positivo para todas las esquinas del volumen.
    Vector3 ojo = sumar(centro, multiplicar(direccion, radio + mapa.margen + 1));
    Vector3 arriba = abs(direccion.y) > 0.95 ? Vector3{0, 0, 1} : Vector3{0, 1, 0};
    Matrix4 vista;
    if (!crearLookAt(ojo, centro, arriba, vista))
        return false;
    double infinito = numeric_limits<double>::infinity();
    Vector3 limitesMin = {infinito, infinito, infinito}, limitesMax = {-infinito, -infinito, -infinito};
    for (int i = 0; i < 8; i++) {
        Vector3 esquina = {i & 1 ? maximo.x : minimo.x, i & 2 ? maximo.y : minimo.y, i & 4 ? maximo.z : minimo.z};
        extenderLimites(transformarPunto(vista, esquina), limitesMin, limitesMax);
    }
    double centroX = (limitesMin.x + limitesMax.x) / 2;
    double centroY = (limitesMin.y + limitesMax.y) / 2;
    // La proyeccion ortografica existente es centrada: trasladar sus ejes X/Y en la vista.
    vista.elementos[0][3] -= centroX;
    vista.elementos[1][3] -= centroY;
    Matrix4 proyeccion;
    if (!crearOrtografica(limitesMax.x - limitesMin.x + 2 * mapa.margen,
        limitesMax.y - limitesMin.y + 2 * mapa.margen, max(0.001, limitesMin.z - mapa.margen),
        limitesMax.z + mapa.margen, proyeccion))
        return false;
    mapa.vista = vista;
    mapa.proyeccion = proyeccion;
    mapa.luzVP = multiplicar(proyeccion, vista);
    return true;
}

}


ShadowMap::ShadowMap() {

    profundidad.configurar(1024, 1024);
}


bool configurarShadowMap(ShadowMap& mapa, int ancho, int alto) {

    if (ancho == mapa.profundidad.obtenerAncho() && alto == mapa.profundidad.obtenerAlto())
        return true;
    if (!mapa.profundidad.configurar(ancho, alto))
        return false;
    invalidarShadowMap(mapa);
    return true;
}


void invalidarShadowMap(ShadowMap& mapa) {

    mapa.necesitaRegenerarse = true;
    mapa.valido = false;
}


bool actualizarShadowMap(ShadowMap& mapa, const vector<ObjetoRender>& objetos, const LuzDireccional& luz) {

    auto fallar = [&mapa]() {
        invalidarShadowMap(mapa);
        return false;
    };

    if (!esFinito(luz.direccion) || magnitud(luz.direccion) == 0 || !isfinite(mapa.margen) || mapa.margen <= 0)
        return fallar();
    Vector3 direccion = normalizar(luz.direccion);
    if (magnitudCuadrada(direccion) == 0)
        return fallar();
    vector<double>& estado = mapa.estadoActual;
    estado.clear();
    agregarEstado(estado, direccion);
    estado.push_back(mapa.margen);
    estado.push_back(mapa.profundidad.obtenerAncho());
    estado.push_back(mapa.profundidad.obtenerAlto());
    estado.push_back(mapa.limitesFijos);
    if (mapa.limitesFijos) {
        if (!esFinito(mapa.minimo) || !esFinito(mapa.maximo)
            || mapa.minimo.x >= mapa.maximo.x || mapa.minimo.y >= mapa.maximo.y || mapa.minimo.z >= mapa.maximo.z)
            return fallar();
        agregarEstado(estado, mapa.minimo);
        agregarEstado(estado, mapa.maximo);
    }
    double infinito = numeric_limits<double>::infinity();
    Vector3 minimo = {infinito, infinito, infinito}, maximo = {-infinito, -infinito, -infinito};
    bool hayGeometria = false;
    for (const ObjetoRender& objeto : objetos) {
        if (!objeto.malla || (!objeto.proyectaSombras && !objeto.recibeSombras))
            continue;
        estado.push_back(objeto.proyectaSombras);
        estado.push_back(objeto.recibeSombras);
        estado.push_back(double(objeto.malla->vertices.size()));
        // Registrar la matriz evita perder cambios de transformacion en geometria degenerada.
        for (const auto& fila : objeto.modelo.elementos) {
            for (double valor : fila) {
                if (!isfinite(valor))
                    return fallar();
                estado.push_back(valor);
            }
        }
        for (const Vertice& vertice : objeto.malla->vertices) {
            Vector3 mundo = transformarPunto(objeto.modelo, vertice.posicion);
            if (!esFinito(mundo))
                return fallar();
            agregarEstado(estado, mundo);
            extenderLimites(mundo, minimo, maximo);
            hayGeometria = true;
        }
        estado.push_back(double(objeto.malla->triangulos.size()));
        for (const Triangulo& triangulo : objeto.malla->triangulos) {
            for (size_t indice : triangulo.indices)
                estado.push_back(double(indice));
        }
    }
    if (!hayGeometria)
        return fallar();
    if (mapa.valido && !mapa.necesitaRegenerarse && estado == mapa.estadoAnterior)
        return true;
    mapa.valido = false;
    if (!ajustarVolumen(mapa, mapa.limitesFijos ? mapa.minimo : minimo,
                         mapa.limitesFijos ? mapa.maximo : maximo, direccion))
        return fallar();
    mapa.profundidad.limpiar();
    for (const ObjetoRender& objeto : objetos) {
        if (objeto.malla && objeto.proyectaSombras)
            renderizarProfundidad(*objeto.malla, objeto.modelo, mapa.luzVP, mapa.profundidad);
    }
    mapa.estadoAnterior = estado;
    mapa.necesitaRegenerarse = false;
    mapa.valido = true;
    mapa.generaciones++;
    return true;
}


double consultarShadowMap(const ShadowMap& mapa, Vector3 posicionMundo, double lambert) {

    if (!mapa.valido || mapa.necesitaRegenerarse || !esFinito(posicionMundo)
        || !isfinite(lambert) || !isfinite(mapa.biasMinimo) || !isfinite(mapa.biasPendiente)
        || mapa.biasMinimo < 0 || mapa.biasPendiente < 0)
        return 1;
    Vector4 clip = multiplicar(mapa.luzVP, Vector4{posicionMundo.x, posicionMundo.y, posicionMundo.z, 1});
    Vector3 ndc;
    double inverso;
    if (!dividirPerspectiva(clip, ndc, inverso) || ndc.x < -1 || ndc.x > 1
        || ndc.y < -1 || ndc.y > 1 || ndc.z < 0 || ndc.z > 1)
        return 1;
    Vector3 pantalla;
    int ancho = mapa.profundidad.obtenerAncho(), alto = mapa.profundidad.obtenerAlto();
    if (!transformarViewport(ndc, ancho, alto, pantalla))
        return 1;
    int x = int(round(pantalla.x)), y = int(round(pantalla.y));
    int radio = clamp(int(mapa.calidad), 0, 2);
    double bias = max(mapa.biasMinimo, mapa.biasPendiente * (1 - clamp(lambert, 0.0, 1.0)));
    int iluminadas = 0;
    for (int desplazamientoY = -radio; desplazamientoY <= radio; desplazamientoY++) {
        for (int desplazamientoX = -radio; desplazamientoX <= radio; desplazamientoX++) {
            // leer() devuelve infinito fuera de limites: esas muestras cuentan iluminadas.
            float almacenada = mapa.profundidad.leer(x + desplazamientoX, y + desplazamientoY);
            iluminadas += ndc.z - bias <= double(almacenada);
        }
    }
    int lado = 2 * radio + 1;
    return double(iluminadas) / (lado * lado);
}


void exportarShadowMap(const ShadowMap& mapa, ostream& salida) {

    int ancho = mapa.profundidad.obtenerAncho(), alto = mapa.profundidad.obtenerAlto();
    salida << "P3\n" << ancho << " " << alto << "\n255\n";
    for (int y = 0; y < alto; y++) {
        for (int x = 0; x < ancho; x++) {
            double z = mapa.profundidad.leer(x, y);
            int canal = isfinite(z) ? int(round(clamp(z, 0.0, 1.0) * 255)) : 255;
            salida << canal << " " << canal << " " << canal << "\n";
        }
    }
}
