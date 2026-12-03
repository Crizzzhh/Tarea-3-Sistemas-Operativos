#pragma once
#include <string>
#include <vector>

constexpr int LIBRE = -1;
constexpr int SIN_PUNTERO = -1;
constexpr int BYTES_PUNTERO = 4;

struct Hueco {
    int inicio;
    int largo;
};

class Disco {
public:
    Disco(int tamano_mb, int bloque_kb);
    int total() const;
    int libres() const;
    int ocupados() const;
    int bloque_kb() const;
    int bytes_bloque() const;
    bool libre(int b) const;
    int dueno(int b) const;
    void ocupar(int b, int archivo);
    void liberar(int b);
    void enlazar(int b, int siguiente);
    int siguiente(int b) const;
    std::vector<int> bloques_libres() const;
    std::vector<Hueco> huecos() const;
    int mayor_hueco() const;
    int primer_hueco(int n) const;
    double fragmentacion_externa() const;
    std::string mapa(int ancho) const;

private:
    int bloque_kb_;
    std::vector<int> dueno_;
    std::vector<int> siguiente_;
    int libres_;
};
