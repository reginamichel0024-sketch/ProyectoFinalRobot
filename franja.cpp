#include "franja.h"

#include <algorithm> // PF: std::max, std::min
#include <cstdlib>   // PF: std::abs

Carril analizarFranja(const std::vector<std::uint8_t> &perfil, const ParametrosFranja &p,
                      int anchoReferencia)
{
    Carril c;
    const int ancho = static_cast<int>(perfil.size());
    const int mitad = ancho / 2;
    c.centro = mitad;
    if (ancho == 0)
        return c;

    // ¿La columna x es raya? Clara sobre asfalto oscuro, u oscura sobre piso claro.
    auto esRaya = [&](int x) {
        return p.rayasOscuras ? perfil[x] <= p.umbral : perfil[x] >= p.umbral;
    };

    // PF: modo «una línea al centro». Se buscan todos los tramos de columnas que son raya y
    // se elige el más cercano al centro de la imagen. El error es el centro de ESA línea menos
    // el centro de la imagen: negativo = la línea quedó a la izquierda = hay que girar a la
    // izquierda (el mismo signo que con dos tiras, así la máquina de estados no cambia).
    //
    // PF: para que no lo distraigan otras cosas oscuras del salón:
    //  - solo se busca en la zona central (anchoBusqueda); lo de las orillas no cuenta;
    //  - un tramo muy delgado (junta del piso, ruido) no cuenta;
    //  - se prefiere el tramo más cercano a donde estaba la línea en el cuadro ANTERIOR
    //    (la línea no salta de un lado a otro en 1/30 de segundo; una mochila sí aparece).
    if (p.lineaCentral) {
        const int margen = static_cast<int>((1.0 - p.anchoBusqueda) / 2.0 * ancho);
        const int desde = std::max(0, margen), hasta = std::min(ancho, ancho - margen);
        const int referencia = (p.centroPrevio >= desde && p.centroPrevio < hasta)
                                   ? p.centroPrevio : mitad;
        int mejorInicio = -1, mejorFin = -1, mejorDistancia = ancho;
        for (int x = desde; x < hasta;) {
            if (!esRaya(x)) { ++x; continue; }
            const int inicio = x;
            while (x < hasta && esRaya(x)) ++x;
            const int fin = x - 1;
            if (fin - inicio + 1 < p.anchoLineaMin * ancho)
                continue;   // demasiado delgado: no es la cinta
            const int distancia = std::abs((inicio + fin) / 2 - referencia);
            if (distancia < mejorDistancia) {
                mejorDistancia = distancia;
                mejorInicio = inicio;
                mejorFin = fin;
            }
        }
        if (mejorInicio < 0)
            return c;   // no hay línea: Lineas::Ninguna
        if (mejorFin - mejorInicio + 1 > p.anchoLineaMax * ancho)
            return c;   // una sombra enorme: tampoco es línea
        c.lineas = Lineas::Central;
        c.izquierda = mejorInicio;   // los dos bordes de la cinta (puntos magenta)
        c.derecha = mejorFin;
        c.ancho = mejorFin - mejorInicio + 1;
        c.centro = (mejorInicio + mejorFin) / 2;
        c.error = c.centro - mitad;
        return c;
    }

    // Del centro hacia afuera: la primera columna que es raya, a cada lado.
    for (int x = mitad - 1; x >= 0; --x) {
        if (esRaya(x)) { c.izquierda = x; break; }
    }
    for (int x = mitad; x < ancho; ++x) {
        if (esRaya(x)) { c.derecha = x; break; }
    }

    if (c.izquierda >= 0 && c.derecha >= 0) {
        c.ancho = c.derecha - c.izquierda;
        if (c.ancho < p.anchoMin * ancho) {
            // Demasiado angosto: no es el carril
            // (la meta a cuadros, un reflejo, una raya al centro).
            c.lineas = Lineas::Ninguna;
            return c;
        }
        if (c.ancho <= p.anchoMax * ancho) {
            c.lineas = Lineas::Dos;
            c.centro = (c.izquierda + c.derecha) / 2;
            c.error = c.centro - mitad;
            return c;
        }
        // Demasiado ancho (la pista se abre en dos): nos quedamos con la raya derecha.
        c.izquierda = -1;
    }
    if (c.izquierda >= 0) {
        c.lineas = Lineas::SoloIzquierda;
        c.ancho = anchoReferencia;
        c.centro = c.izquierda + anchoReferencia / 2;
        c.error = c.centro - mitad;
    } else if (c.derecha >= 0) {
        c.lineas = Lineas::SoloDerecha;
        c.ancho = anchoReferencia;
        c.centro = c.derecha - anchoReferencia / 2;
        c.error = c.centro - mitad;
    }
    return c;   // sin rayas: Lineas::Ninguna, error 0
}

const char *nombre(Lineas lineas)
{
    switch (lineas) {
    case Lineas::Ninguna: return "ninguna";
    case Lineas::SoloIzquierda: return "solo izquierda";
    case Lineas::SoloDerecha: return "solo derecha";
    case Lineas::Dos: return "dos";
    case Lineas::Central: return "linea central";   // PF
    }
    return "?";
}
