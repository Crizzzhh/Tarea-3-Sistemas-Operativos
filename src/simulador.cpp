#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <sstream>
#include <thread>
#include "simulador.h"

constexpr int SEG_CREAR = 2;
constexpr int SEG_INICIO_EVENTOS = 30;
constexpr int SEG_EVENTOS = 5;
constexpr int MAX_BLOQUES_MAPA = 512;
constexpr int ANCHO_MAPA = 64;
constexpr int MAX_BLOQUES_LISTA = 8;

namespace {

struct Estado {
    Parametros p;
    Disco disco;
    std::mt19937 rng;
    std::map<int, Archivo> archivos;
    int creados = 0;
    int eliminados = 0;
    long long suma_accesos = 0;
    int consultas = 0;
    int max_accesos = 0;
    double suma_frag = 0.0;
    int mediciones_frag = 0;
    double max_frag = 0.0;
    std::string motivo = "simulacion detenida";
};

std::string lista(const std::vector<int> &v) {
    std::ostringstream os;
    int n = static_cast<int>(v.size());
    for (int i = 0; i < n; i++) {
        if (n > MAX_BLOQUES_LISTA && i == MAX_BLOQUES_LISTA - 1) {
            os << "... " << v[n - 1];
            break;
        }
        os << v[i] << (i + 1 < n ? " " : "");
    }
    return os.str();
}

double fragmentacion(const Estado &e) {
    return e.p.metodo == Metodo::Contigua ? e.disco.fragmentacion_externa() : 0.0;
}

void describir_fragmentacion(const Estado &e) {
    const Disco &d = e.disco;
    std::printf("%.2f%% (%zu huecos libres, mayor hueco %d de %d bloques libres", fragmentacion(e), d.huecos().size(),
                d.mayor_hueco(), d.libres());
    if (e.p.metodo != Metodo::Contigua)
        std::printf("; no afecta a la asignacion %s porque cualquier bloque libre sirve, dispersion del espacio libre %.2f%%",
                    nombre_metodo(e.p.metodo).c_str(), d.fragmentacion_externa());
    std::printf(")\n");
}

std::string nombre(int id) { return "F" + std::to_string(id); }

void encabezado(int t) { std::cout << "[t=" << t << "s] "; }

bool crear(Estado &e, int t) {
    std::uniform_int_distribution<int> tam(e.p.min_kb, e.p.max_kb);
    Archivo a;
    a.id = e.creados + 1;
    a.tamano_kb = tam(e.rng);
    Falla f = asignar(e.disco, e.p.metodo, a, e.rng);
    encabezado(t);
    if (f != Falla::Ninguna) {
        int n = bloques_datos(e.disco, e.p.metodo, a.tamano_kb);
        int k = e.p.metodo == Metodo::Indexada ? bloques_indice(e.disco, n) : 0;
        std::cout << "No se puede crear " << nombre(a.id) << " (" << a.tamano_kb << " KB, " << n + k
                  << " bloques): ";
        if (f == Falla::Fragmentacion) {
            e.motivo = "fragmentacion externa: hay " + std::to_string(e.disco.libres()) +
                       " bloques libres pero el mayor hueco contiguo es de " +
                       std::to_string(e.disco.mayor_hueco());
        } else {
            e.motivo = "espacio insuficiente: se necesitan " + std::to_string(n + k) +
                       " bloques y quedan " + std::to_string(e.disco.libres());
        }
        std::cout << e.motivo << "\n";
        return false;
    }
    e.creados++;
    std::cout << "Crear " << nombre(a.id) << " (" << a.tamano_kb << " KB): ";
    if (e.p.metodo == Metodo::Contigua) {
        std::cout << a.datos.size() << " bloques contiguos [" << a.datos.front() << ".."
                  << a.datos.back() << "]";
    } else if (e.p.metodo == Metodo::Enlazada) {
        std::cout << a.datos.size() << " bloques enlazados (" << BYTES_PUNTERO
                  << " B de puntero c/u): " << lista(a.datos);
    } else {
        std::cout << a.datos.size() << " bloques de datos + " << a.indices.size()
                  << " bloque(s) indice [" << lista(a.indices) << "], datos: " << lista(a.datos);
    }
    std::cout << " | libres=" << e.disco.libres() << "/" << e.disco.total() << "\n";
    e.archivos[a.id] = std::move(a);
    return true;
}

std::map<int, Archivo>::iterator al_azar(Estado &e) {
    std::uniform_int_distribution<int> d(0, static_cast<int>(e.archivos.size()) - 1);
    auto it = e.archivos.begin();
    std::advance(it, d(e.rng));
    return it;
}

void eliminar(Estado &e, int t) {
    encabezado(t);
    if (e.archivos.empty()) {
        std::cout << "Eliminar: no hay archivos en el disco\n";
        return;
    }
    auto it = al_azar(e);
    int bloques = static_cast<int>(it->second.datos.size() + it->second.indices.size());
    liberar(e.disco, it->second);
    std::cout << "Eliminar " << nombre(it->first) << " (" << it->second.tamano_kb << " KB): se liberan "
              << bloques << " bloques | libres=" << e.disco.libres() << "/" << e.disco.total() << "\n";
    e.archivos.erase(it);
    e.eliminados++;
}

void acceder(Estado &e, int t) {
    encabezado(t);
    if (e.archivos.empty()) {
        std::cout << "Acceso: no hay archivos en el disco\n";
        return;
    }
    const Archivo &a = al_azar(e)->second;
    std::uniform_int_distribution<long long> pos(0, static_cast<long long>(a.tamano_kb) * 1024 - 1);
    Ubicacion u = localizar(e.disco, e.p.metodo, a, pos(e.rng));
    std::cout << "Acceso a " << nombre(a.id) << ", posicion logica " << u.posicion << " B -> bloque logico "
              << u.bloque_logico << " -> bloque fisico " << u.bloque_fisico;
    if (u.bloque_indice != SIN_PUNTERO) std::cout << " (puntero en bloque indice " << u.bloque_indice << ")";
    std::cout << " | accesos=" << u.accesos << "\n";
    e.suma_accesos += u.accesos;
    e.consultas++;
    if (u.accesos > e.max_accesos) e.max_accesos = u.accesos;
}

void medir_fragmentacion(Estado &e, int t) {
    double f = fragmentacion(e);
    e.suma_frag += f;
    e.mediciones_frag++;
    if (f > e.max_frag) e.max_frag = f;
    encabezado(t);
    std::cout << "Fragmentacion externa: " << std::flush;
    describir_fragmentacion(e);
    std::fflush(stdout);
    if (e.disco.total() <= MAX_BLOQUES_MAPA) std::cout << e.disco.mapa(ANCHO_MAPA);
}

void estadisticas(const Estado &e, int t) {
    int indices = 0;
    long long kb_datos = 0;
    for (const auto &par : e.archivos) {
        indices += static_cast<int>(par.second.indices.size());
        kb_datos += par.second.tamano_kb;
    }
    const Disco &d = e.disco;
    std::cout << "\n========== ESTADISTICAS FINALES ==========\n";
    std::cout << "Motivo de termino: " << e.motivo << "\n";
    std::printf("Tiempo simulado: %d s | metodo: %s | bloque: %d KB\n", t, nombre_metodo(e.p.metodo).c_str(),
                d.bloque_kb());
    std::printf("Bloques: total=%d, ocupados=%d, libres=%d\n", d.total(), d.ocupados(), d.libres());
    std::printf("Utilizacion del disco: %.2f%% de los bloques\n", 100.0 * d.ocupados() / d.total());
    std::printf("Datos almacenados: %lld KB de %lld KB ocupados", kb_datos,
                static_cast<long long>(d.ocupados()) * d.bloque_kb());
    if (e.p.metodo == Metodo::Indexada) std::printf(" (incluye %d bloques indice)", indices);
    if (e.p.metodo == Metodo::Enlazada) std::printf(" (cada bloque reserva %d B para el puntero)", BYTES_PUNTERO);
    std::printf("\n");
    std::printf("Archivos: creados=%d, eliminados=%d, en disco=%zu\n", e.creados, e.eliminados,
                e.archivos.size());
    std::cout << "Fragmentacion externa final: " << std::flush;
    describir_fragmentacion(e);
    if (e.mediciones_frag > 0)
        std::printf("Fragmentacion externa registrada: promedio %.2f%%, maxima %.2f%% (%d mediciones)\n",
                    e.suma_frag / e.mediciones_frag, e.max_frag, e.mediciones_frag);
    if (e.consultas > 0)
        std::printf("Accesos para localizar bloques: promedio %.2f, maximo %d (%d consultas)\n",
                    static_cast<double>(e.suma_accesos) / e.consultas, e.max_accesos, e.consultas);
    else
        std::printf("Accesos para localizar bloques: no hubo consultas (la simulacion termino antes de los %d s)\n",
                    SEG_INICIO_EVENTOS);
    std::fflush(stdout);
}

}

void simular(const Parametros &p) {
    Estado e{p, Disco(p.disco_mb, p.bloque_kb), std::mt19937(p.semilla), {}};
    std::cout << "\nDisco de " << p.disco_mb << " MB dividido en " << e.disco.total() << " bloques de "
              << p.bloque_kb << " KB | metodo " << nombre_metodo(p.metodo) << " | archivos de " << p.min_kb
              << " a " << p.max_kb << " KB | semilla " << p.semilla << "\n";
    if (p.metodo == Metodo::Indexada)
        std::cout << "Cada bloque indice guarda " << punteros_por_bloque(e.disco) << " punteros de "
                  << BYTES_PUNTERO << " B\n";
    std::cout << "Se crea un archivo cada " << SEG_CREAR << " s; desde los " << SEG_INICIO_EVENTOS
              << " s se elimina un archivo y se accede a otro cada " << SEG_EVENTOS << " s\n\n";

    auto inicio = std::chrono::steady_clock::now();
    int t = 0;
    for (;;) {
        t++;
        std::this_thread::sleep_until(inicio + std::chrono::seconds(t));
        if (t >= SEG_INICIO_EVENTOS && t % SEG_EVENTOS == 0) {
            eliminar(e, t);
            acceder(e, t);
            medir_fragmentacion(e, t);
        }
        bool sigue = t % SEG_CREAR != 0 || crear(e, t);
        std::cout << std::flush;
        if (!sigue) break;
    }
    estadisticas(e, t);
}
