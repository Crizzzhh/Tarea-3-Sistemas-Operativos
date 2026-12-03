# Simulador de asignación de archivos en disco — Tarea 3 de Sistemas Operativos

Integrantes: Cristian Hernández, Diego Soto


##LINK VIDEO YOUTUBE
https://youtu.be/cvyRym2WBn8

## Compilación

```
make
```

Ejecuta `g++ -Wall -Wextra -std=c++17 -o simulador src/*.cpp -lpthread` y compila sin warnings. `make clean` borra el ejecutable.

## Ejecución

```
./simulador
```

El programa pide por teclado, en este orden:

| Parámetro | Validación |
|---|---|
| Tamaño del disco (MB) | entero entre 1 y 4096 |
| Tamaño de bloque (KB) | entero entre 1 y 1024 que divida exactamente al disco y deje al menos 2 bloques |
| Mecanismo de asignación | `1`/`contigua`, `2`/`enlazada` o `3`/`indexada` |
| Tamaño mínimo de archivo (KB) | entre 1 y la capacidad del disco |
| Tamaño máximo de archivo (KB) | entre el mínimo y la capacidad del disco |
| Semilla aleatoria | entero no negativo, o Enter para una semilla al azar |

Si un valor no es válido, el programa explica por qué y lo vuelve a pedir. La semilla permite repetir exactamente la misma simulación.

También se pueden entregar los parámetros desde un archivo, uno por línea: `./simulador < parametros.txt`.

Parámetros recomendados para ver todos los eventos en 1 a 2 minutos y con el mapa del disco en pantalla: disco de 2 MB, bloques de 4 KB, archivos de 20 a 100 KB.

## Funcionamiento

- Cada **2 segundos** se crea un archivo de tamaño aleatorio dentro del rango y se le asignan bloques según el mecanismo elegido. Se muestran los bloques que recibió.
- Desde el **segundo 30**, cada **5 segundos**:
  1. se elimina un archivo al azar y se liberan sus bloques;
  2. se accede a una posición lógica al azar de un archivo al azar y se muestran el bloque lógico, el bloque físico y la cantidad de accesos a disco necesarios;
  3. se mide y registra la fragmentación externa. Si el disco tiene 512 bloques o menos, también se dibuja el mapa del disco: `.` es un bloque libre y cada símbolo es el archivo dueño (su número en base 36).
- Cuando un archivo no cabe (falta espacio o, en contigua, ningún hueco es suficiente por fragmentación externa), la simulación termina y muestra las estadísticas finales: utilización del disco, archivos creados y eliminados, fragmentación externa final, promedio y máxima registradas, y promedio de accesos para localizar bloques.

## Estructura del código

| Archivo | Contenido |
|---|---|
| `src/disco.h/.cpp` | Clase `Disco`: el disco dividido en bloques. Guarda el dueño de cada bloque (o libre), el puntero al siguiente bloque, la cantidad de bloques libres, los huecos libres contiguos, la fragmentación externa y el mapa. |
| `src/asignacion.h/.cpp` | Estructura `Archivo` (bloques de datos, bloques índice y tabla de punteros) y las funciones `asignar`, `liberar` y `localizar` para los tres mecanismos. |
| `src/simulador.h/.cpp` | Bucle de la simulación con los eventos de 2 y 5 segundos, la impresión de los eventos y las estadísticas finales. |
| `src/main.cpp` | Ingreso y validación de los parámetros. |

## Decisiones de diseño

1. **Bloques y punteros.** El disco tiene `disco_MB × 1024 / bloque_KB` bloques. Los punteros a bloques ocupan 4 bytes.
2. **Contigua.** Usa *first fit*: el primer hueco libre con largo suficiente. Para localizar un byte se calcula `inicio + posición / tamaño_bloque`, con 1 acceso.
3. **Enlazada.** Cada bloque reserva 4 bytes para el puntero al siguiente bloque, así que guarda `tamaño_bloque − 4` bytes de datos. Por eso un archivo puede necesitar más bloques que en los otros métodos. Los bloques se eligen al azar entre los libres, para mostrar que no necesitan estar juntos. Para llegar al bloque lógico *i* se recorre la cadena desde el primer bloque: *i + 1* accesos.
4. **Indexada.** Cada bloque índice guarda `tamaño_bloque / 4` punteros. Si un archivo necesita más punteros, se usan varios bloques índice enlazados: cada uno, salvo el último, reserva un puntero para el siguiente índice. Estos bloques índice se cuentan como espacio ocupado. Para localizar se leen los bloques índice necesarios y luego el bloque de datos: normalmente 2 accesos, y uno más por cada bloque índice adicional.
5. **Fragmentación externa.** Se mide como `1 − mayor_hueco_libre / bloques_libres`. Por ejemplo, 75 % significa que el hueco contiguo más grande es solo un cuarto del espacio libre. Solo la asignación contigua sufre fragmentación externa, porque necesita bloques seguidos. En enlazada e indexada cualquier bloque libre sirve, así que se reporta 0 % y se muestra aparte la dispersión del espacio libre.
6. **Término.** La simulación termina cuando un archivo no cabe. En contigua se distingue si fue por falta de espacio o por fragmentación externa (hay bloques libres suficientes, pero no seguidos).
7. **Tiempo.** Un solo hilo avanza segundo a segundo con `sleep_until` sobre un reloj monotónico, para que los intervalos de 2 y 5 segundos no se desfasen. En los segundos múltiplos de 5 (desde el 30) primero se elimina, luego se accede, se mide la fragmentación y al final se crea el archivo que corresponda.
8. **Archivos simulados.** No se crean archivos reales; solo se registra qué bloques ocupa cada uno.
