#pragma once
#include "asignacion.h"

struct Parametros {
    int disco_mb;
    int bloque_kb;
    Metodo metodo;
    int min_kb;
    int max_kb;
    unsigned semilla;
};

void simular(const Parametros &p);
