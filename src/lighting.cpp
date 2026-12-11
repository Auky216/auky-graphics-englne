#include <algorithm>
#include <cmath>

#include "lighting.h"
#include "math_utils.h"

using namespace std;

namespace {

double especularUnitario(Vector3 normal, Vector3 luz, Vector3 vista, double brillo) {

    if (productoPunto(normal, luz) <= 0 || magnitudCuadrada(vista) == 0)
        return 0;
    Vector3 mitad = normalizar(sumar(luz, normalizar(vista)));
    return pow(max(0.0, productoPunto(normal, mitad)), brillo);
}

}


Vector3 colorFlotante(Color color) {

    return {color.rojo / 255.0, color.verde / 255.0, color.azul / 255.0};
}


Color convertirColor(Vector3 color) {

    auto canal = [](double valor) {
        if (!isfinite(valor))
            return valor > 0 ? 255 : 0;
        return int(round(clamp(valor, 0.0, 1.0) * 255));
    };
    return {canal(color.x), canal(color.y), canal(color.z)};
}


bool prepararIluminacion(const ParametrosIluminacion& parametros, IluminacionPreparada& resultado) {

    if (!colorValido(parametros.ambiental.color) || !colorValido(parametros.direccional.color)
        || !isfinite(parametros.ambiental.intensidad) || parametros.ambiental.intensidad < 0
        || !isfinite(parametros.direccional.intensidad) || parametros.direccional.intensidad < 0
        || !esFinito(parametros.direccional.direccion) || magnitud(parametros.direccional.direccion) == 0)
        return false;
    IluminacionPreparada luz = {normalizar(parametros.direccional.direccion),
        multiplicar(colorFlotante(parametros.ambiental.color), parametros.ambiental.intensidad),
        multiplicar(colorFlotante(parametros.direccional.color), parametros.direccional.intensidad)};
    if (!esFinito(luz.direccion) || magnitudCuadrada(luz.direccion) == 0)
        return false;
    resultado = luz;
    return true;
}


bool prepararMaterial(const Material& material, MaterialPreparado& resultado) {

    if (!validarMaterial(material))
        return false;
    Vector3 base = colorFlotante(material.colorBase);
    resultado = {multiplicar(base, material.ambiental), multiplicar(base, material.difuso),
                 material.especular, material.brillo};
    return true;
}


double calcularLambert(Vector3 normal, Vector3 direccionLuz) {

    if (!esFinito(normal) || !esFinito(direccionLuz))
        return 0;
    return max(0.0, productoPunto(normalizar(normal), normalizar(direccionLuz)));
}


double calcularBlinnPhong(Vector3 normal, Vector3 direccionLuz, Vector3 direccionVista, double brillo) {

    if (!esFinito(normal) || !esFinito(direccionLuz) || !esFinito(direccionVista)
        || !isfinite(brillo) || brillo < 1)
        return 0;
    return especularUnitario(normalizar(normal), normalizar(direccionLuz), direccionVista, brillo);
}


ContribucionLuz calcularContribucion(const MaterialPreparado& material, Vector3 normal, Vector3 direccionVista, const IluminacionPreparada& luz) {

    ContribucionLuz resultado;
    resultado.ambiental = multiplicarComponentes(material.ambiental, luz.ambiental);
    double lambert = max(0.0, productoPunto(normal, luz.direccion));
    resultado.difusa = multiplicar(multiplicarComponentes(material.difuso, luz.directa), lambert);
    if (material.especular > 0 && lambert > 0) {
        double especular = especularUnitario(normal, luz.direccion, direccionVista, material.brillo);
        resultado.especular = multiplicar(luz.directa, material.especular * especular);
    }
    return resultado;
}


Color aplicarIluminacion(const Material& material, Vector3 normal, Vector3 direccionLuz, Vector3 direccionVista, double visibilidad) {

    ParametrosIluminacion parametros;
    parametros.direccional.direccion = direccionLuz;
    IluminacionPreparada luz;
    MaterialPreparado preparado;
    if (!prepararIluminacion(parametros, luz) || !prepararMaterial(material, preparado) || !isfinite(visibilidad))
        return Colores::NEGRO;
    ContribucionLuz contribucion = calcularContribucion(preparado, normalizar(normal), direccionVista, luz);
    return convertirColor(sumar(contribucion.ambiental,
        multiplicar(sumar(contribucion.difusa, contribucion.especular), clamp(visibilidad, 0.0, 1.0))));
}
