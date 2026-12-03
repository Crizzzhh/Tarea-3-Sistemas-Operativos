#pragma once
#include <random>
#include <string>
#include <vector>
#include "disco.h"

enum class Metodo { Contigua, Enlazada, Indexada };

enum class Falla { Ninguna, SinEspacio, Fragmentacion };

struct Archivo {
    int id = 0;
    int tamano_kb = 0;
    std::vector<int> datos;
    std::vector<int> indices;
    std::vector<std::vector<int>> tabla;
};

struct Ubicacion {
    long long posicion;
    int bloque_logico;
    int bloque_fisico;
    int bloque_indice;
    int accesos;
};

std::string nombre_metodo(Metodo m);
int punteros_por_bloque(const Disco &d);
int bloques_datos(const Disco &d, Metodo m, int tamano_kb);
int bloques_indice(const Disco &d, int datos);
Falla asignar(Disco &d, Metodo m, Archivo &a, std::mt19937 &rng);
void liberar(Disco &d, const Archivo &a);
Ubicacion localizar(const Disco &d, Metodo m, const Archivo &a, long long posicion);
