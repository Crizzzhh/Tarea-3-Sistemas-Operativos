#include <algorithm>
#include "asignacion.h"

std::string nombre_metodo(Metodo m) {
    if (m == Metodo::Contigua) return "contigua";
    if (m == Metodo::Enlazada) return "enlazada";
    return "indexada";
}

int punteros_por_bloque(const Disco &d) { return d.bytes_bloque() / BYTES_PUNTERO; }

static int techo(long long a, long long b) { return static_cast<int>((a + b - 1) / b); }

int bloques_datos(const Disco &d, Metodo m, int tamano_kb) {
    long long bytes = static_cast<long long>(tamano_kb) * 1024;
    int util = m == Metodo::Enlazada ? d.bytes_bloque() - BYTES_PUNTERO : d.bytes_bloque();
    return techo(bytes, util);
}

int bloques_indice(const Disco &d, int datos) {
    int p = punteros_por_bloque(d);
    if (datos <= p) return 1;
    return techo(datos - 1, p - 1);
}

static std::vector<int> tomar_libres(const Disco &d, int n, std::mt19937 &rng) {
    std::vector<int> libres = d.bloques_libres();
    std::shuffle(libres.begin(), libres.end(), rng);
    libres.resize(n);
    return libres;
}

Falla asignar(Disco &d, Metodo m, Archivo &a, std::mt19937 &rng) {
    int n = bloques_datos(d, m, a.tamano_kb);
    int k = m == Metodo::Indexada ? bloques_indice(d, n) : 0;
    if (n + k > d.libres()) return Falla::SinEspacio;

    if (m == Metodo::Contigua) {
        int inicio = d.primer_hueco(n);
        if (inicio < 0) return Falla::Fragmentacion;
        for (int i = 0; i < n; i++) {
            d.ocupar(inicio + i, a.id);
            a.datos.push_back(inicio + i);
        }
        return Falla::Ninguna;
    }

    std::vector<int> elegidos = tomar_libres(d, n + k, rng);
    for (int b : elegidos) d.ocupar(b, a.id);

    if (m == Metodo::Enlazada) {
        a.datos = elegidos;
        for (int i = 0; i < n; i++) d.enlazar(a.datos[i], i + 1 < n ? a.datos[i + 1] : SIN_PUNTERO);
        return Falla::Ninguna;
    }

    a.indices.assign(elegidos.begin(), elegidos.begin() + k);
    a.datos.assign(elegidos.begin() + k, elegidos.end());
    int p = punteros_por_bloque(d);
    a.tabla.assign(k, {});
    int j = 0;
    for (int i = 0; i < n; i++) {
        int capacidad = j < k - 1 ? p - 1 : p;
        if (static_cast<int>(a.tabla[j].size()) == capacidad) j++;
        a.tabla[j].push_back(a.datos[i]);
    }
    for (int i = 0; i < k; i++) d.enlazar(a.indices[i], i + 1 < k ? a.indices[i + 1] : SIN_PUNTERO);
    return Falla::Ninguna;
}

void liberar(Disco &d, const Archivo &a) {
    for (int b : a.datos) d.liberar(b);
    for (int b : a.indices) d.liberar(b);
}

Ubicacion localizar(const Disco &d, Metodo m, const Archivo &a, long long posicion) {
    Ubicacion u{posicion, 0, 0, SIN_PUNTERO, 0};
    if (m == Metodo::Contigua) {
        u.bloque_logico = static_cast<int>(posicion / d.bytes_bloque());
        u.bloque_fisico = a.datos[0] + u.bloque_logico;
        u.accesos = 1;
        return u;
    }
    if (m == Metodo::Enlazada) {
        u.bloque_logico = static_cast<int>(posicion / (d.bytes_bloque() - BYTES_PUNTERO));
        int b = a.datos[0];
        u.accesos = 1;
        for (int i = 0; i < u.bloque_logico; i++) {
            b = d.siguiente(b);
            u.accesos++;
        }
        u.bloque_fisico = b;
        return u;
    }
    u.bloque_logico = static_cast<int>(posicion / d.bytes_bloque());
    int p = punteros_por_bloque(d);
    int k = static_cast<int>(a.indices.size());
    int resto = u.bloque_logico;
    int j = 0;
    int indice = a.indices[0];
    u.accesos = 1;
    while (j < k - 1 && resto >= p - 1) {
        resto -= p - 1;
        indice = d.siguiente(indice);
        j++;
        u.accesos++;
    }
    u.bloque_indice = indice;
    u.bloque_fisico = a.tabla[j][resto];
    u.accesos++;
    return u;
}
