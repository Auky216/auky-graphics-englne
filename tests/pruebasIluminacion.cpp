#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <sstream>

#include "lighting.h"
#include "geometry.h"
#include "transform.h"
#include "math_utils.h"
#include "shadowmap.h"
#include "clipping.h"
#include "camera.h"
#include "framebuffer.h"

using namespace std;

namespace {

bool cercaLuz(double a, double b) {

    return abs(a - b) < 1e-8;
}


void comprobarNormal(Vector3 a, Vector3 b) {

    assert(distancia(a, b) < 1e-8);
}


int codificar(Color color) {

    return color.rojo * 65536 + color.verde * 256 + color.azul;
}


vector<int> imagenLuz() {

    vector<int> imagen;
    for (int y = 0; y < LARGO; y++) {
        for (int x = 0; x < ANCHO; x++)
            imagen.push_back(codificar(obtenerPixel(x, y)));
    }
    return imagen;
}


void probarNormales() {

    comprobarNormal(calcularNormalCara({0, 0, 0}, {1, 0, 0}, {0, 1, 0}), {0, 0, 1});
    comprobarNormal(calcularNormalCara({0, 0, 0}, {0, 1, 0}, {1, 0, 0}), {0, 0, -1});
    comprobarNormal(calcularNormalCara({0, 0, 0}, {1, 1, 1}, {2, 2, 2}), {0, 0, 0});
    Malla ponderada = {{{{0, 0, 0}}, {{2, 0, 0}}, {{0, 2, 0}}, {{0, 0, 1}}, {{1, 0, 0}}},
                       {{{0, 1, 2}}, {{0, 3, 4}}, {{0, 0, 0}}, {{100, 0, 1}}}};
    calcularNormalesVertices(ponderada);
    comprobarNormal(ponderada.vertices[0].normal, normalizar(Vector3{0, 1, 4}));
    assert(ponderada.normalesCaras.size() == 4);
    comprobarNormal(ponderada.normalesCaras[2], {0, 0, 0});
    Malla esfera = generarEsfera(2);
    assert(!esfera.normalesPorCara);
    for (const Vertice& vertice : esfera.vertices)
        comprobarNormal(vertice.normal, normalizar(vertice.posicion));
    assert(generarCubo(2).normalesPorCara);
    assert(generarPiramide(2, 2, 2).normalesPorCara);
    Malla plano = generarPlano(2, 2);
    for (const Vertice& vertice : plano.vertices)
        comprobarNormal(vertice.normal, {0, 1, 0});

    Matrix4 modelo = multiplicar(matrizTraslacion({10, 20, 30}), matrizEscalamiento({2, 1, 3}));
    Matrix3 normal;
    assert(crearMatrizNormal(modelo, normal));
    Vector3 transformada = transformarNormal(normalizar(Vector3{1, 1, 0}), normal);
    comprobarNormal(transformada, normalizar(Vector3{0.5, 1, 0}));
    assert(cercaLuz(productoPunto(transformada, transformarDireccion(modelo, {1, -1, 0})), 0));
    Matrix3 sinTraslacion;
    assert(crearMatrizNormal(matrizEscalamiento({2, 1, 3}), sinTraslacion));
    assert(aproximadamenteIguales(normal, sinTraslacion));
    assert(!crearMatrizNormal(matrizEscalamiento({1, 0, 1}), normal));
    assert(aproximadamenteIguales(normal, sinTraslacion));
    comprobarNormal(transformarNormal({0, 0, 0}, normal), {0, 0, 0});
}


void probarLuz() {

    Material material;
    assert(validarMaterial(material));
    material.brillo = 0;
    assert(!validarMaterial(material));
    material.brillo = 32;
    material.difuso = -1;
    assert(!validarMaterial(material));
    material.difuso = 2;
    assert(!validarMaterial(material));
    material.difuso = 1;
    material.colorBase.rojo = 300;
    assert(!validarMaterial(material));
    material.colorBase = Colores::BLANCO;
    material.ambiental = 0.25;
    material.especular = 0.5;
    assert(cercaLuz(calcularLambert({0, 2, 0}, {0, 3, 0}), 1));
    assert(calcularLambert({0, -1, 0}, {0, 1, 0}) == 0);
    assert(calcularLambert({1, 0, 0}, {0, 1, 0}) == 0);
    assert(calcularLambert({0, 0, 0}, {0, 1, 0}) == 0);
    assert(calcularLambert({numeric_limits<double>::quiet_NaN(), 0, 0}, {0, 1, 0}) == 0);
    assert(cercaLuz(calcularBlinnPhong({0, 1, 0}, {0, 1, 0}, {0, 1, 0}, 32), 1));
    assert(calcularBlinnPhong({0, -1, 0}, {0, 1, 0}, {0, 1, 0}, 32) == 0);
    assert(calcularBlinnPhong({0, 1, 0}, {0, 1, 0}, {0, -1, 0}, 32) == 0);
    assert(calcularBlinnPhong({0, 1, 0}, {0, 1, 0}, {0, 0, 0}, 32) == 0);

    ParametrosIluminacion parametros;
    parametros.ambiental.intensidad = 0.4;
    parametros.direccional.direccion = {0, 1, 0};
    parametros.direccional.intensidad = 0.6;
    IluminacionPreparada luz;
    MaterialPreparado preparado;
    assert(prepararIluminacion(parametros, luz));
    assert(prepararMaterial(material, preparado));
    auto contribucion = calcularContribucion(preparado, {0, 1, 0}, {0, 1, 0}, luz);
    comprobarNormal(contribucion.ambiental, {0.1, 0.1, 0.1});
    comprobarNormal(contribucion.difusa, {0.6, 0.6, 0.6});
    comprobarNormal(contribucion.especular, {0.3, 0.3, 0.3});
    contribucion = calcularContribucion(preparado, {0, -1, 0}, {0, 1, 0}, luz);
    comprobarNormal(contribucion.difusa, {0, 0, 0});
    comprobarNormal(contribucion.especular, {0, 0, 0});
    Color sombra = aplicarIluminacion(material, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, 0);
    assert(sombra.rojo > 0 && sombra.rojo < 255); // La ambiental sobrevive a la sombra.
    Color saturado = convertirColor({-1, 0.5, 3});
    assert(saturado.rojo == 0 && saturado.verde == 128 && saturado.azul == 255);
    parametros.direccional.direccion = {0, 0, 0};
    assert(!prepararIluminacion(parametros, luz));
}


void probarAtributosPerspectiva() {

    Vector3 pesos = {1.0 / 3, 1.0 / 3, 1.0 / 3};
    double inverso = (1 + 0.5 + 0.25) / 3;
    Vector3 atributo = interpolarPerspectiva({1, 0, 0}, {0, 0.5, 0}, {0, 0, 0.25}, pesos, inverso);
    comprobarNormal(atributo, {4.0 / 7, 2.0 / 7, 1.0 / 7});
    comprobarNormal(interpolarPerspectiva({1, 2, 3}, {}, {}, pesos, 0), {0, 0, 0});
    VerticeClip a = {{0, 0, -1, 1}, {0, 0, 0}};
    VerticeClip b = {{0, 0, 1, 3}, {2, 4, 6}};
    a.normal = {0, 0, 1};
    b.normal = {0, 1, 0};
    a.difusa = {0, 0, 0};
    b.difusa = {1, 1, 1};
    b.especular = {0.4, 0.2, 0};
    b.ambiental = {0.2, 0.2, 0.2};
    VerticeClip resultado;
    assert(intersectarPlano(a, b, planosVision()[4], resultado));
    comprobarNormal(resultado.atributo, {1, 2, 3});
    comprobarNormal(resultado.normal, {0, 0.5, 0.5});
    comprobarNormal(resultado.difusa, {0.5, 0.5, 0.5});
    comprobarNormal(resultado.especular, {0.2, 0.1, 0});
    comprobarNormal(resultado.ambiental, {0.1, 0.1, 0.1});
}


void probarMuestreoSombras() {

    ShadowMap mapa;
    assert(configurarShadowMap(mapa, 5, 5));
    assert(!configurarShadowMap(mapa, 0, 5));
    mapa.valido = true;
    mapa.necesitaRegenerarse = false;
    mapa.luzVP = identidad4();
    mapa.biasMinimo = 0;
    mapa.biasPendiente = 0;
    assert(mapa.profundidad.probar(2, 2, 0.2));
    mapa.calidad = CalidadSombras::Basica;
    assert(consultarShadowMap(mapa, {0, 0, 0.5}, 1) == 0);
    mapa.calidad = CalidadSombras::Media;
    assert(cercaLuz(consultarShadowMap(mapa, {0, 0, 0.5}, 1), 8.0 / 9));
    mapa.calidad = CalidadSombras::Alta;
    assert(cercaLuz(consultarShadowMap(mapa, {0, 0, 0.5}, 1), 24.0 / 25));
    assert(consultarShadowMap(mapa, {2, 0, 0.5}, 1) == 1);
    assert(consultarShadowMap(mapa, {0, 0, 2}, 1) == 1);
    assert(consultarShadowMap(mapa, {0, 0, -1}, 1) == 1);
    assert(isinf(mapa.profundidad.leer(-1, 0)));
    assert(!mapa.profundidad.probar(5, 0, 0.1));
    assert(!mapa.profundidad.probar(0, 5, 0.1));
    mapa.profundidad.limpiar();
    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++)
            mapa.profundidad.probar(x, y, 0.2);
    }
    mapa.calidad = CalidadSombras::Media;
    assert(cercaLuz(consultarShadowMap(mapa, {-1, 1, 0.5}, 1), 5.0 / 9));
    mapa.profundidad.limpiar();
    mapa.profundidad.probar(2, 2, 0.5);
    mapa.calidad = CalidadSombras::Basica;
    mapa.biasMinimo = 0.0002;
    mapa.biasPendiente = 0.001;
    assert(consultarShadowMap(mapa, {0, 0, 0.5001}, 1) == 1);
    assert(consultarShadowMap(mapa, {0, 0, 0.5006}, 1) == 0);
    assert(consultarShadowMap(mapa, {0, 0, 0.5006}, 0) == 1);
    // float en [0,1]: error menor a 3e-8, muy por debajo del bias inicial.
    for (int i = 0; i <= 10000; i++) {
        double z = i / 10000.0;
        assert(abs(double(float(z)) - z) < 3e-8);
    }
    for (int resolucion : {512, 1024, 2048}) {
        assert(configurarShadowMap(mapa, resolucion, resolucion));
        assert(mapa.profundidad.obtenerAncho() == resolucion);
        assert(mapa.profundidad.probar(resolucion - 1, resolucion - 1, 1));
        assert(mapa.profundidad.leer(resolucion - 1, resolucion - 1) == 1);
    }
    ostringstream salida;
    assert(configurarShadowMap(mapa, 2, 2));
    mapa.profundidad.probar(0, 0, 0);
    exportarShadowMap(mapa, salida);
    assert(salida.str().find("P3\n2 2\n255\n0 0 0\n") == 0);
}


void probarPasadaSombras() {

    Malla suelo = generarPlano(6, 6), cubo = generarCubo(2);
    vector<ObjetoRender> objetos(2);
    objetos[0].malla = &suelo;
    objetos[1].malla = &cubo;
    objetos[1].modelo = matrizTraslacion({0, 1, 0});
    ShadowMap mapa;
    configurarShadowMap(mapa, 64, 64);
    mapa.calidad = CalidadSombras::Basica;
    LuzDireccional luz;
    luz.direccion = {0, 1, 0};
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.valido && !mapa.necesitaRegenerarse && mapa.generaciones == 1);
    assert(consultarShadowMap(mapa, {0, 0, 0}, 1) == 0);
    assert(consultarShadowMap(mapa, {2, 0, 2}, 1) == 1);
    assert(consultarShadowMap(mapa, {0, 2, 0}, 1) == 1);
    Vector4 centro = multiplicar(mapa.luzVP, Vector4{0, 0, 0, 1});
    assert(centro.w == 1 && centro.z >= 0 && centro.z <= 1);
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 1);
    objetos[1].material.colorBase = Colores::ROJO;
    mapa.calidad = CalidadSombras::Alta;
    mapa.biasMinimo = 0.0003;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 1); // Muestreo/material no cambian la pasada.
    objetos[1].proyectaSombras = false;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 2);
    mapa.calidad = CalidadSombras::Basica;
    assert(consultarShadowMap(mapa, {0, 0, 0}, 1) == 1);
    objetos[1].proyectaSombras = true;
    objetos[1].recibeSombras = false;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 3);
    objetos[1].modelo = matrizTraslacion({1, 1, 0});
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 4);
    cubo.vertices[0].posicion.x -= 0.1;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 5); // Detectar edicion en la misma direccion de memoria.
    swap(cubo.triangulos[0].indices[0], cubo.triangulos[0].indices[1]);
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 6);
    luz.direccion = {1, 2, 1};
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 7);
    mapa.limitesFijos = true;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 8);
    Camara camara;
    camara.posicion = {0, 4, -8};
    rotarCamara(camara, 0, -0.3);
    ConfiguracionRender3D configuracion;
    configuracion.iluminacion.direccional = luz;
    configuracion.sombreado = ModoSombreado::Phong;
    EstadisticasRender tiempos;
    assert(renderizarEscena(objetos, camara, &mapa, configuracion, tiempos));
    assert(!tiempos.sombraRegenerada);
    moverCamara(camara, {1, 0, 0});
    assert(renderizarEscena(objetos, camara, &mapa, configuracion, tiempos));
    assert(!tiempos.sombraRegenerada && mapa.generaciones == 8);
    mapa.margen += 0.5;
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 9);
    assert(configurarShadowMap(mapa, 80, 64));
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 10);
    invalidarShadowMap(mapa);
    assert(consultarShadowMap(mapa, {0, 0, 0}, 1) == 1);
    assert(actualizarShadowMap(mapa, objetos, luz));
    assert(mapa.generaciones == 11);
    luz.direccion = {0, 0, 0};
    assert(!actualizarShadowMap(mapa, objetos, luz));
    assert(!mapa.valido && mapa.necesitaRegenerarse);
}


void probarSombreadoPipeline() {

    Malla triangulo = {{{{-0.7, -0.7, 0.2}, {0, 0, -1}}, {{0, 0.7, 0.2}, {0, 0, -1}},
                        {{0.7, -0.7, 0.2}, {0, 0, -1}}}, {{{0, 1, 2}}}};
    Material material;
    material.colorBase = Colores::NARANJA;
    ConfiguracionRender3D configuracion;
    configuracion.iluminacion.direccional.direccion = {0, 0, -1};
    Matrix4 identidad = identidad4();
    for (ModoSombreado modo : {ModoSombreado::Flat, ModoSombreado::Gouraud, ModoSombreado::Phong}) {
        configuracion.sombreado = modo;
        iniciarFotograma();
        EstadisticasRender tiempos;
        configuracion.estadisticas = &tiempos;
        renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
        assert(codificar(obtenerPixel(500, 500)) != 0);
        auto imagen = imagenLuz();
        auto fragmentos = tiempos.fragmentos;
        Matrix4 lejano = matrizTraslacion({0, 0, 0.5});
        renderizarMalla(triangulo, lejano, identidad, identidad, Colores::CIAN, configuracion);
        assert(tiempos.fragmentos == fragmentos); // Rechazo temprano antes de iluminar.
        assert(imagen == imagenLuz());
        iniciarFotograma();
        renderizarMalla(triangulo, lejano, identidad, identidad, Colores::CIAN, configuracion);
        renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
        assert(imagen == imagenLuz());
        configuracion.estadisticas = nullptr;
    }
    configuracion.sombreado = ModoSombreado::Phong;
    for (VistaDepuracion modo : {VistaDepuracion::Normales, VistaDepuracion::Profundidad,
        VistaDepuracion::Visibilidad, VistaDepuracion::Difusa, VistaDepuracion::Especular}) {
        configuracion.depuracion = modo;
        iniciarFotograma();
        renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
        assert(isfinite(obtenerProfundidad(500, 500)));
    }

    ShadowMap mapa;
    configurarShadowMap(mapa, 8, 8);
    mapa.valido = true;
    mapa.necesitaRegenerarse = false;
    mapa.calidad = CalidadSombras::Basica;
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++)
            mapa.profundidad.probar(x, y, 0.1);
    }
    configuracion.depuracion = VistaDepuracion::Ninguna;
    configuracion.sombras = &mapa;
    configuracion.recibeSombras = true;
    iniciarFotograma();
    renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
    Color conSombra = obtenerPixel(500, 500);
    configuracion.recibeSombras = false;
    iniciarFotograma();
    renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
    assert(obtenerPixel(500, 500).rojo > conSombra.rojo);
    configuracion.recibeSombras = true;
    material.difuso = 0;
    material.especular = 0;
    EstadisticasRender contador;
    configuracion.estadisticas = &contador;
    iniciarFotograma();
    renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
    assert(contador.consultasSombra == 0);
    configuracion.estadisticas = nullptr;
    configuracion.sombras = nullptr;
    material = {Colores::BLANCO, 0, 1, 0, 32};
    configuracion.iluminacion.direccional.intensidad = 1;
    triangulo.vertices[1].normal = normalizar(Vector3{1, 0, -1});
    triangulo.vertices[2].normal = normalizar(Vector3{-1, 0, -1});
    int resultados[3];
    int indice = 0;
    for (ModoSombreado modo : {ModoSombreado::Flat, ModoSombreado::Gouraud, ModoSombreado::Phong}) {
        configuracion.sombreado = modo;
        iniciarFotograma();
        renderizarMalla(triangulo, identidad, identidad, identidad, material, configuracion);
        resultados[indice++] = obtenerPixel(500, 500).rojo;
    }
    assert(resultados[0] == 255);
    assert(resultados[1] < resultados[2] && resultados[2] < resultados[0]);
    iniciarFotograma();
    renderizarMalla(triangulo, matrizEscalamiento({1, 1, 0}), identidad, identidad, material, configuracion);
    assert(isinf(obtenerProfundidad(500, 500)));
}

}


void probarIluminacionSombras() {

    probarNormales();
    probarLuz();
    probarAtributosPerspectiva();
    probarMuestreoSombras();
    probarPasadaSombras();
    probarSombreadoPipeline();
}
