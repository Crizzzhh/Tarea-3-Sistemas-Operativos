#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include "simulador.h"

static std::string leer_linea(const std::string &mensaje) {
    std::cout << mensaje << std::flush;
    std::string linea;
    if (!std::getline(std::cin, linea)) {
        std::cout << "\nEntrada terminada antes de completar los parametros.\n";
        std::exit(1);
    }
    size_t a = linea.find_first_not_of(" \t\r");
    size_t b = linea.find_last_not_of(" \t\r");
    return a == std::string::npos ? "" : linea.substr(a, b - a + 1);
}

static bool convertir(const std::string &s, long long &v) {
    if (s.empty()) return false;
    try {
        size_t usados = 0;
        v = std::stoll(s, &usados);
        return usados == s.size();
    } catch (...) {
        return false;
    }
}

static int pedir_entero(const std::string &mensaje, long long minimo, long long maximo) {
    for (;;) {
        long long v;
        if (convertir(leer_linea(mensaje), v) && v >= minimo && v <= maximo) return static_cast<int>(v);
        std::cout << "  Valor invalido: ingrese un entero entre " << minimo << " y " << maximo << ".\n";
    }
}

static Metodo pedir_metodo() {
    for (;;) {
        std::string s = leer_linea("Mecanismo de asignacion (1 = contigua, 2 = enlazada, 3 = indexada): ");
        for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (s == "1" || s == "contigua") return Metodo::Contigua;
        if (s == "2" || s == "enlazada") return Metodo::Enlazada;
        if (s == "3" || s == "indexada") return Metodo::Indexada;
        std::cout << "  Opcion invalida: escriba 1, 2, 3 o el nombre del mecanismo.\n";
    }
}

static unsigned pedir_semilla() {
    for (;;) {
        std::string s = leer_linea("Semilla aleatoria (Enter = aleatoria): ");
        if (s.empty()) return std::random_device{}();
        long long v;
        if (convertir(s, v) && v >= 0 && v <= 4294967295LL) return static_cast<unsigned>(v);
        std::cout << "  Valor invalido: ingrese un entero no negativo o deje vacio.\n";
    }
}

int main() {
    std::cout << "=== Simulador de asignacion de archivos en disco ===\n";
    Parametros p;
    p.disco_mb = pedir_entero("Tamano del disco (MB): ", 1, 4096);
    for (;;) {
        p.bloque_kb = pedir_entero("Tamano de bloque (KB): ", 1, 1024);
        long long kb_disco = static_cast<long long>(p.disco_mb) * 1024;
        if (p.bloque_kb * 2LL > kb_disco)
            std::cout << "  El bloque es demasiado grande: el disco debe tener al menos 2 bloques.\n";
        else if (kb_disco % p.bloque_kb != 0)
            std::cout << "  El tamano de bloque debe dividir exactamente al disco (" << kb_disco << " KB).\n";
        else
            break;
    }
    p.metodo = pedir_metodo();
    long long capacidad = static_cast<long long>(p.disco_mb) * 1024;
    p.min_kb = pedir_entero("Tamano minimo de archivo (KB): ", 1, capacidad);
    p.max_kb = pedir_entero("Tamano maximo de archivo (KB): ", p.min_kb, capacidad);
    p.semilla = pedir_semilla();
    simular(p);
    return 0;
}
