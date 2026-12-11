#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>
#include <stdexcept>

#include "config.h"
#include "color.h"
#include "framebuffer.h"
#include "renderer2D.h"
#include "geometry.h"
#include "transform.h"
#include "math_utils.h"
#include "camera.h"
#include "projection.h"
#include "renderer3D.h"
#include "shadowmap.h"

// Ejemplo anterior de rasterizacion 2D.
void pintarEjemplo2D() {

    limpiarPantalla(Colores::NEGRO);

    pintarRectangulo(
        100, 100, 400, 400,
        Colores::ROJO
    );

    pintarRectanguloRelleno(
        600, 100, 900, 400,
        Colores::VERDE
    );

    pintarLinea(
        100, 500, 900, 800,
        Colores::AZUL
    );

    // Dos triangulos que comparten una arista, sin huecos ni doble cobertura.
    pintarTrianguloRelleno({100, 550}, {400, 550}, {400, 850}, Colores::CIAN);
    pintarTrianguloRelleno({100, 550}, {400, 850}, {100, 850}, Colores::MORADO);

    pintarTriangulo({500, 550}, {750, 850}, {950, 600}, Colores::AMARILLO);
    pintarTrianguloRelleno({-80, 420}, {160, 420}, {40, 650}, Colores::NARANJA);
    pintarPoligono({{450, 80}, {550, 50}, {620, 140}, {540, 240}, {440, 180}},
                   Colores::ROSADO);
    pintarLinea(-100, 950, 1100, 900, Colores::BLANCO);

}


// Escena 3D: suelo, cubo, esfera y piramide a distintas profundidades.
// Las mallas y sus normales permanecen vivas durante todas las comparativas/benchmarks.
std::vector<ObjetoRender> crearObjetosDemo(const std::vector<Malla>& mallas) {

    std::vector<ObjetoRender> objetos(4);
    Transformacion suelo, cubo, esfera, piramide;
    suelo.posicion = {0, -1, 5};
    cubo.posicion = {-2.4, 0, 2};
    cubo.rotacion = {gradosARadianes(10), gradosARadianes(30), gradosARadianes(5)};
    cubo.escala = {0.8, 0.8, 0.8};
    esfera.posicion = {0, 0.2, 4.2};
    piramide.posicion = {2.7, -1, 6};
    piramide.rotacion.y = gradosARadianes(-20);
    const Transformacion transformaciones[] = {suelo, cubo, esfera, piramide};
    const Color colores[] = {Colores::GRIS, Colores::CIAN, Colores::NARANJA, Colores::MAGENTA};
    for (std::size_t i = 0; i < objetos.size(); i++) {
        objetos[i].malla = &mallas[i];
        objetos[i].modelo = componerTransformacion(transformaciones[i]);
        objetos[i].material.colorBase = colores[i];
        objetos[i].material.ambiental = 0.4;
    }
    objetos[0].material.especular = 0;
    objetos[1].material.especular = 0.25;
    objetos[2].material.especular = 0.8;
    objetos[2].material.brillo = 64;
    objetos[3].material.especular = 0.4;
    objetos[3].material.brillo = 16;
    return objetos;
}


void mostrarTiempos(const EstadisticasRender& tiempos) {

    std::cerr << std::fixed << std::setprecision(3)
        << "Sombras: " << tiempos.sombraMs << " ms; transformacion/clipping: " << tiempos.transformacionMs
        << " ms; rasterizacion: " << tiempos.rasterizacionMs << " ms; iluminacion: " << tiempos.iluminacionMs
        << " ms; total: " << tiempos.totalMs << " ms (sin PPM).\n";
}


bool guardarComparativas(const std::vector<ObjetoRender>& objetos, const Camara& camara, ShadowMap& mapa, ConfiguracionRender3D configuracion) {

    std::filesystem::create_directories("renders/fase4");
    const ModoSombreado modos[] = {ModoSombreado::SinIluminacion, ModoSombreado::Flat,
        ModoSombreado::Gouraud, ModoSombreado::Phong, ModoSombreado::Phong, ModoSombreado::Phong, ModoSombreado::Phong};
    const char* nombres[] = {"sin_iluminacion", "flat", "gouraud", "phong", "sombras_basicas", "pcf3", "pcf5"};
    configuracion.modoAlambre = false;
    configuracion.descartarCaras = true;
    configuracion.depuracion = VistaDepuracion::Ninguna;
    for (int i = 0; i < 7; i++) {
        configuracion.sombreado = modos[i];
        mapa.calidad = i == 4 ? CalidadSombras::Basica : (i == 6 ? CalidadSombras::Alta : CalidadSombras::Media);
        EstadisticasRender tiempos;
        if (!renderizarEscena(objetos, camara, i >= 4 ? &mapa : nullptr, configuracion, tiempos))
            return false;
        std::ofstream archivo(std::string("renders/fase4/") + nombres[i] + ".ppm");
        renderizar(archivo);
        if (!archivo)
            return false;
        std::cerr << nombres[i] << ": ";
        mostrarTiempos(tiempos);
    }
    std::ofstream archivo("renders/fase4/shadowmap.ppm");
    exportarShadowMap(mapa, archivo);
    return bool(archivo);
}


// Medias de tres pasadas frias y tres con cache, tras una pasada de calentamiento.
// La escritura del CSV y los PPM queda fuera de los intervalos medidos.
bool ejecutarBenchmarks(const std::vector<ObjetoRender>& objetos, const Camara& camara, ShadowMap& mapa, ConfiguracionRender3D configuracion) {

    std::filesystem::create_directories("renders/fase4");
    std::ofstream archivo("renders/fase4/benchmark.csv");
    archivo << "modo,resolucion,sombra_ms,transformacion_ms,rasterizacion_ms,iluminacion_ms,total_frio_ms,total_cache_ms,fragmentos,consultas_sombra\n";
    const char* nombres[] = {"sin_sombras", "basico", "pcf3", "pcf5"};
    configuracion.sombreado = ModoSombreado::Phong;
    configuracion.modoAlambre = false;
    configuracion.descartarCaras = true;
    configuracion.depuracion = VistaDepuracion::Ninguna;
    for (int modo = 0; modo < 4; modo++) {
        mapa.calidad = modo <= 1 ? CalidadSombras::Basica : (modo == 2 ? CalidadSombras::Media : CalidadSombras::Alta);
        ShadowMap* sombras = modo == 0 ? nullptr : &mapa;
        EstadisticasRender tiempos, suma;
        if (!renderizarEscena(objetos, camara, sombras, configuracion, tiempos))
            return false;
        double cache = 0;
        for (int repeticion = 0; repeticion < 3; repeticion++) {
            if (sombras)
                invalidarShadowMap(mapa);
            if (!renderizarEscena(objetos, camara, sombras, configuracion, tiempos))
                return false;
            suma.sombraMs += tiempos.sombraMs / 3;
            suma.transformacionMs += tiempos.transformacionMs / 3;
            suma.rasterizacionMs += tiempos.rasterizacionMs / 3;
            suma.iluminacionMs += tiempos.iluminacionMs / 3;
            suma.totalMs += tiempos.totalMs / 3;
        }
        for (int repeticion = 0; repeticion < 3; repeticion++) {
            if (!renderizarEscena(objetos, camara, sombras, configuracion, tiempos))
                return false;
            cache += tiempos.totalMs / 3;
        }
        archivo << std::fixed << std::setprecision(3) << nombres[modo] << ',' << mapa.profundidad.obtenerAncho()
            << ',' << suma.sombraMs << ',' << suma.transformacionMs << ',' << suma.rasterizacionMs
            << ',' << suma.iluminacionMs << ',' << suma.totalMs << ',' << cache
            << ',' << tiempos.fragmentos << ',' << tiempos.consultasSombra << '\n';
        std::cerr << nombres[modo] << ": ";
        mostrarTiempos(suma);
        std::cerr << "Total reutilizando mapa: " << cache << " ms.\n";
    }
    return bool(archivo);
}


int main(int cantidadArgumentos, char* argumentos[]) {

    ConfiguracionRender3D configuracion;
    configuracion.sombreado = ModoSombreado::Phong;
    configuracion.iluminacion.direccional.direccion = {-3, 6, -4};
    ShadowMap mapa;
    // Bias ajustado visualmente para el volumen amplio del suelo y PCF; el modulo
    // conserva los valores iniciales 0.0002/0.001 para otras escenas.
    mapa.biasMinimo = 0.003;
    mapa.biasPendiente = 0.012;
    bool minimoManual = false, pendienteManual = false;
    bool sombras = true, comparativas = false, benchmark = false, verMapa = false, ejemplo2D = false;
    try {
        for (int i = 1; i < cantidadArgumentos; i++) {
            std::string opcion = argumentos[i];
            if (opcion == "--sin-iluminacion") configuracion.sombreado = ModoSombreado::SinIluminacion;
            else if (opcion == "--flat") configuracion.sombreado = ModoSombreado::Flat;
            else if (opcion == "--gouraud") configuracion.sombreado = ModoSombreado::Gouraud;
            else if (opcion == "--phong" || opcion == "--solido") configuracion.sombreado = ModoSombreado::Phong;
            else if (opcion == "--alambre") configuracion.modoAlambre = true;
            else if (opcion == "--sin-sombras") sombras = false;
            else if (opcion == "--basico") mapa.calidad = CalidadSombras::Basica;
            else if (opcion == "--pcf3") mapa.calidad = CalidadSombras::Media;
            else if (opcion == "--pcf5") mapa.calidad = CalidadSombras::Alta;
            else if (opcion == "--normales") configuracion.depuracion = VistaDepuracion::Normales;
            else if (opcion == "--profundidad") configuracion.depuracion = VistaDepuracion::Profundidad;
            else if (opcion == "--visibilidad") configuracion.depuracion = VistaDepuracion::Visibilidad;
            else if (opcion == "--difusa") configuracion.depuracion = VistaDepuracion::Difusa;
            else if (opcion == "--especular") configuracion.depuracion = VistaDepuracion::Especular;
            else if (opcion == "--shadowmap") verMapa = true;
            else if (opcion == "--comparativas") comparativas = true;
            else if (opcion == "--benchmark") benchmark = true;
            else if (opcion == "--2d") ejemplo2D = true;
            else if (opcion.rfind("--resolucion=", 0) == 0) {
                std::string valor = opcion.substr(13);
                if (valor != "512" && valor != "1024" && valor != "2048")
                    throw std::invalid_argument("Resolucion permitida: 512, 1024 o 2048");
                int resolucion = std::stoi(valor);
                if (!configurarShadowMap(mapa, resolucion, resolucion))
                    return 1;
            } else if (opcion.rfind("--bias-minimo=", 0) == 0 || opcion.rfind("--bias-pendiente=", 0) == 0) {
                std::string valor = opcion.substr(opcion.find('=') + 1);
                std::size_t leidos = 0;
                double bias = std::stod(valor, &leidos);
                if (leidos != valor.size() || !std::isfinite(bias) || bias < 0)
                    throw std::invalid_argument("Bias invalido");
                if (opcion.rfind("--bias-minimo=", 0) == 0) {
                    mapa.biasMinimo = bias;
                    minimoManual = true;
                } else {
                    mapa.biasPendiente = bias;
                    pendienteManual = true;
                }
            } else {
                throw std::invalid_argument("Opcion desconocida: " + opcion);
            }
        }
        // Preset de la demo: el bias varia con el tamano del texel; opciones manuales lo sustituyen.
        double factorResolucion = 1024.0 / mapa.profundidad.obtenerAncho();
        if (!minimoManual) mapa.biasMinimo *= factorResolucion;
        if (!pendienteManual) mapa.biasPendiente *= factorResolucion;
        // Para recuperar las figuras 2D, ejecutar ./renderer --2d.
        if (ejemplo2D) {
            pintarEjemplo2D();
            renderizar();
            return 0;
        }
        std::vector<Malla> mallas = {generarPlano(16, 22), generarCubo(2), generarEsfera(1.2), generarPiramide(2.5, 2.5, 3)};
        std::vector<ObjetoRender> objetos = crearObjetosDemo(mallas);
        Camara camara;
        camara.posicion = {0, 3, -7};
        rotarCamara(camara, gradosARadianes(2), gradosARadianes(-13));
        // Alambre muestra tambien las caras posteriores; solido descarta sus caras.
        configuracion.descartarCaras = !configuracion.modoAlambre;
        if (comparativas)
            return guardarComparativas(objetos, camara, mapa, configuracion) ? 0 : 1;
        if (benchmark)
            return ejecutarBenchmarks(objetos, camara, mapa, configuracion) ? 0 : 1;
        if (verMapa) {
            if (!actualizarShadowMap(mapa, objetos, configuracion.iluminacion.direccional))
                return 1;
            exportarShadowMap(mapa, std::cout);
            return 0;
        }
        EstadisticasRender tiempos;
        if (!renderizarEscena(objetos, camara, sombras ? &mapa : nullptr, configuracion, tiempos))
            return 1;
        mostrarTiempos(tiempos);
        renderizar();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
