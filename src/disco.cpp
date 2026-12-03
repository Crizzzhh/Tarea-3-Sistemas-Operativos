#include "disco.h"

Disco::Disco(int tamano_mb, int bloque_kb)
    : bloque_kb_(bloque_kb),
      dueno_(static_cast<size_t>(tamano_mb) * 1024 / bloque_kb, LIBRE),
      siguiente_(dueno_.size(), SIN_PUNTERO),
      libres_(static_cast<int>(dueno_.size())) {}

int Disco::total() const { return static_cast<int>(dueno_.size()); }
int Disco::libres() const { return libres_; }
int Disco::ocupados() const { return total() - libres_; }
int Disco::bloque_kb() const { return bloque_kb_; }
int Disco::bytes_bloque() const { return bloque_kb_ * 1024; }
bool Disco::libre(int b) const { return dueno_[b] == LIBRE; }
int Disco::dueno(int b) const { return dueno_[b]; }

void Disco::ocupar(int b, int archivo) {
    if (dueno_[b] == LIBRE) libres_--;
    dueno_[b] = archivo;
}

void Disco::liberar(int b) {
    if (dueno_[b] != LIBRE) libres_++;
    dueno_[b] = LIBRE;
    siguiente_[b] = SIN_PUNTERO;
}

void Disco::enlazar(int b, int siguiente) { siguiente_[b] = siguiente; }
int Disco::siguiente(int b) const { return siguiente_[b]; }

std::vector<int> Disco::bloques_libres() const {
    std::vector<int> v;
    v.reserve(libres_);
    for (int b = 0; b < total(); b++)
        if (dueno_[b] == LIBRE) v.push_back(b);
    return v;
}

std::vector<Hueco> Disco::huecos() const {
    std::vector<Hueco> v;
    int b = 0;
    while (b < total()) {
        if (dueno_[b] != LIBRE) {
            b++;
            continue;
        }
        int inicio = b;
        while (b < total() && dueno_[b] == LIBRE) b++;
        v.push_back({inicio, b - inicio});
    }
    return v;
}

int Disco::mayor_hueco() const {
    int mayor = 0;
    for (const Hueco &h : huecos())
        if (h.largo > mayor) mayor = h.largo;
    return mayor;
}

int Disco::primer_hueco(int n) const {
    for (const Hueco &h : huecos())
        if (h.largo >= n) return h.inicio;
    return -1;
}

double Disco::fragmentacion_externa() const {
    if (libres_ == 0) return 0.0;
    return 100.0 * (1.0 - static_cast<double>(mayor_hueco()) / libres_);
}

std::string Disco::mapa(int ancho) const {
    static const std::string simbolos = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    std::string s;
    for (int b = 0; b < total(); b++) {
        if (b % ancho == 0) s += "  ";
        s += dueno_[b] == LIBRE ? '.' : simbolos[dueno_[b] % simbolos.size()];
        if (b % ancho == ancho - 1 || b == total() - 1) s += '\n';
    }
    return s;
}
