#include "partida.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define MAX_ELEMENTOS 1000000

typedef struct {
    char firma[8];
    int version;
    int filas;
    int columnas;
    int soles;
    int vida_casa;
    int fase;
    int oleada_actual;
    int tiempo_restante;
    int zombies_basicos_pendientes;
    int zombies_bandera_pendientes;
    long long edad_ultimo_tick;
    long long edad_ultima_generacion_zombie;
    long long edad_ultimo_movimiento_zombie;
    long long edad_ultimo_movimiento_flag;
    long long edad_ultimo_disparo;
    long long edad_ultima_generacion_soles;
    long long edad_ultimo_danio_casa;
    long long edad_ultima_generacion_soles_girasol;
    uint64_t cantidad_proyectiles;
    uint64_t cantidad_soles;
} DatosPartida;

static long long calcular_edad(time_t fecha, time_t ahora) {
    double diferencia = difftime(ahora, fecha);
    if (diferencia < 0)
        return 0;
    return (long long)diferencia;
}

static time_t reconstruir_fecha(time_t ahora, long long edad) {
    return ahora - (time_t)edad;
}

int guardar_partida(const char *nombre_archivo, Mapa *mapa,
                    EstadoJuego *estado, int soles, int vida_casa) {
    if (mapa == NULL || estado == NULL || mapa->celdas == NULL ||
        mapa->vidas == NULL || mapa->filas <= 0 || mapa->columnas <= 0 ||
        mapa->filas > 1000 || mapa->columnas > 1000 ||
        estado->cantidad_proyectiles > MAX_ELEMENTOS ||
        estado->cantidad_soles > MAX_ELEMENTOS ||
        (estado->cantidad_proyectiles > 0 && estado->proyectiles == NULL) ||
        (estado->cantidad_soles > 0 && estado->soles_tablero == NULL))
        return 0;

    FILE *archivo = fopen(nombre_archivo, "wb");
    if (archivo == NULL)
        return 0;

    time_t ahora = time(NULL);
    DatosPartida datos = {0};
    memcpy(datos.firma, "PVZSAVE", 7);
    datos.version = 1;
    datos.filas = mapa->filas;
    datos.columnas = mapa->columnas;
    datos.soles = soles;
    datos.vida_casa = vida_casa;
    datos.fase = estado->fase;
    datos.oleada_actual = estado->oleada_actual;
    datos.tiempo_restante = estado->tiempo_restante;
    datos.zombies_basicos_pendientes = estado->zombies_basicos_pendientes;
    datos.zombies_bandera_pendientes = estado->zombies_bandera_pendientes;
    datos.edad_ultimo_tick = calcular_edad(estado->ultimo_tick, ahora);
    datos.edad_ultima_generacion_zombie = calcular_edad(estado->ultima_generacion_zombie, ahora);
    datos.edad_ultimo_movimiento_zombie = calcular_edad(estado->ultimo_movimiento_zombie, ahora);
    datos.edad_ultimo_movimiento_flag = calcular_edad(estado->ultimo_movimiento_flag, ahora);
    datos.edad_ultimo_disparo = calcular_edad(estado->ultimo_disparo, ahora);
    datos.edad_ultima_generacion_soles = calcular_edad(estado->ultima_generacion_soles, ahora);
    datos.edad_ultimo_danio_casa = calcular_edad(estado->ultimo_danio_casa, ahora);
    datos.edad_ultima_generacion_soles_girasol = calcular_edad(estado->ultima_generacion_soles_girasol, ahora);
    datos.cantidad_proyectiles = (uint64_t)estado->cantidad_proyectiles;
    datos.cantidad_soles = (uint64_t)estado->cantidad_soles;

    int correcto = fwrite(&datos, sizeof(datos), 1, archivo) == 1;

    for (int fila = 0; correcto && fila < mapa->filas; fila++)
        correcto = fwrite(mapa->celdas[fila], sizeof(int), (size_t)mapa->columnas, archivo) == (size_t)mapa->columnas;

    for (int fila = 0; correcto && fila < mapa->filas; fila++)
        correcto = fwrite(mapa->vidas[fila], sizeof(int), (size_t)mapa->columnas, archivo) == (size_t)mapa->columnas;

    if (correcto && datos.cantidad_proyectiles > 0)
        correcto = fwrite(estado->proyectiles, sizeof(Proyectil), (size_t)datos.cantidad_proyectiles, archivo) == (size_t)datos.cantidad_proyectiles;

    if (correcto && datos.cantidad_soles > 0)
        correcto = fwrite(estado->soles_tablero, sizeof(Sol), (size_t)datos.cantidad_soles, archivo) == (size_t)datos.cantidad_soles;

    if (fclose(archivo) != 0)
        correcto = 0;

    return correcto;
}

int cargar_partida(const char *nombre_archivo, Mapa *mapa,
                   EstadoJuego *estado, int *soles, int *vida_casa) {
    if (mapa == NULL || estado == NULL || soles == NULL || vida_casa == NULL ||
        mapa->celdas == NULL || mapa->vidas == NULL)
        return 0;

    FILE *archivo = fopen(nombre_archivo, "rb");
    if (archivo == NULL)
        return 0;

    DatosPartida datos;
    if (fread(&datos, sizeof(datos), 1, archivo) != 1) {
        fclose(archivo);
        return 0;
    }

    if (memcmp(datos.firma, "PVZSAVE", 7) != 0 || datos.version != 1 ||
        datos.filas != mapa->filas || datos.columnas != mapa->columnas ||
        datos.fase < PREPARACION || datos.fase > TERMINADO ||
        datos.oleada_actual < 0 || datos.tiempo_restante < 0 ||
        datos.soles < 0 || datos.vida_casa < 0 ||
        datos.zombies_basicos_pendientes < 0 || datos.zombies_bandera_pendientes < 0 ||
        datos.cantidad_proyectiles > MAX_ELEMENTOS || datos.cantidad_soles > MAX_ELEMENTOS) {
        fclose(archivo);
        return 0;
    }

    size_t cantidad_celdas = (size_t)datos.filas * (size_t)datos.columnas;
    int *celdas = malloc(cantidad_celdas * sizeof(int));
    int *vidas = malloc(cantidad_celdas * sizeof(int));
    Proyectil *proyectiles = NULL;
    Sol *soles_tablero = NULL;

    if (datos.cantidad_proyectiles > 0)
        proyectiles = malloc((size_t)datos.cantidad_proyectiles * sizeof(Proyectil));
    if (datos.cantidad_soles > 0)
        soles_tablero = malloc((size_t)datos.cantidad_soles * sizeof(Sol));

    if (celdas == NULL || vidas == NULL ||
        (datos.cantidad_proyectiles > 0 && proyectiles == NULL) ||
        (datos.cantidad_soles > 0 && soles_tablero == NULL)) {
        free(celdas); free(vidas); free(proyectiles); free(soles_tablero);
        fclose(archivo);
        return 0;
    }

    int correcto = 1;
    for (int fila = 0; correcto && fila < datos.filas; fila++)
        correcto = fread(&celdas[(size_t)fila * datos.columnas], sizeof(int), (size_t)datos.columnas, archivo) == (size_t)datos.columnas;
    for (int fila = 0; correcto && fila < datos.filas; fila++)
        correcto = fread(&vidas[(size_t)fila * datos.columnas], sizeof(int), (size_t)datos.columnas, archivo) == (size_t)datos.columnas;
    if (correcto && datos.cantidad_proyectiles > 0)
        correcto = fread(proyectiles, sizeof(Proyectil), (size_t)datos.cantidad_proyectiles, archivo) == (size_t)datos.cantidad_proyectiles;
    if (correcto && datos.cantidad_soles > 0)
        correcto = fread(soles_tablero, sizeof(Sol), (size_t)datos.cantidad_soles, archivo) == (size_t)datos.cantidad_soles;
    fclose(archivo);

    for (size_t i = 0; correcto && i < cantidad_celdas; i++)
        if (celdas[i] < PASTO || celdas[i] > FLAG_ZOMBIE || vidas[i] < 0)
            correcto = 0;
    for (size_t i = 0; correcto && i < (size_t)datos.cantidad_proyectiles; i++)
        if (!isfinite(proyectiles[i].columna) || proyectiles[i].fila < 0 ||
            proyectiles[i].fila >= datos.filas || proyectiles[i].columna < -1.0f ||
            proyectiles[i].columna > datos.columnas + 1.0f)
            correcto = 0;
    for (size_t i = 0; correcto && i < (size_t)datos.cantidad_soles; i++)
        if (!isfinite(soles_tablero[i].posicion_x) || !isfinite(soles_tablero[i].posicion_y) ||
            !isfinite(soles_tablero[i].destino_y) || soles_tablero[i].valor <= 0)
            correcto = 0;

    if (!correcto) {
        free(celdas); free(vidas); free(proyectiles); free(soles_tablero);
        return 0;
    }

    for (int fila = 0; fila < mapa->filas; fila++)
        for (int columna = 0; columna < mapa->columnas; columna++) {
            size_t indice = (size_t)fila * mapa->columnas + columna;
            mapa->celdas[fila][columna] = celdas[indice];
            mapa->vidas[fila][columna] = vidas[indice];
        }
    free(celdas);
    free(vidas);

    free(estado->proyectiles);
    free(estado->soles_tablero);
    estado->proyectiles = proyectiles;
    estado->cantidad_proyectiles = (size_t)datos.cantidad_proyectiles;
    estado->capacidad_proyectiles = (size_t)datos.cantidad_proyectiles;
    estado->soles_tablero = soles_tablero;
    estado->cantidad_soles = (size_t)datos.cantidad_soles;
    estado->capacidad_soles = (size_t)datos.cantidad_soles;

    estado->fase = (enum fase_juego)datos.fase;
    estado->oleada_actual = datos.oleada_actual;
    estado->tiempo_restante = datos.tiempo_restante;
    estado->zombies_basicos_pendientes = datos.zombies_basicos_pendientes;
    estado->zombies_bandera_pendientes = datos.zombies_bandera_pendientes;

    time_t ahora = time(NULL);
    estado->ultimo_tick = reconstruir_fecha(ahora, datos.edad_ultimo_tick);
    estado->ultima_generacion_zombie = reconstruir_fecha(ahora, datos.edad_ultima_generacion_zombie);
    estado->ultimo_movimiento_zombie = reconstruir_fecha(ahora, datos.edad_ultimo_movimiento_zombie);
    estado->ultimo_movimiento_flag = reconstruir_fecha(ahora, datos.edad_ultimo_movimiento_flag);
    estado->ultimo_disparo = reconstruir_fecha(ahora, datos.edad_ultimo_disparo);
    estado->ultima_generacion_soles = reconstruir_fecha(ahora, datos.edad_ultima_generacion_soles);
    estado->ultimo_danio_casa = reconstruir_fecha(ahora, datos.edad_ultimo_danio_casa);
    estado->ultima_generacion_soles_girasol = reconstruir_fecha(ahora, datos.edad_ultima_generacion_soles_girasol);

    estado->ultimo_update_proyectiles = SDL_GetTicks();
    estado->ultimo_update_soles = SDL_GetTicks();
    *soles = datos.soles;
    *vida_casa = datos.vida_casa;
    return 1;
}
