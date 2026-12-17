#include "Tarea2.h"
#include <stdlib.h>
#include <time.h>

#define VELOCIDAD_PROYECTIL 5.0
#define VELOCIDAD_SOL 45.0
#define TAMANO_CELDA 128.0f

//agregar un sol al tablero
static void agregar_sol(EstadoJuego *estado, float posicion_x,
                        float posicion_y, float destino_y, int cantidad) {
    if (estado->cantidad_soles == estado->capacidad_soles) {
        size_t nueva_capacidad = estado->capacidad_soles == 0
            ? 8 : estado->capacidad_soles * 2;

        Sol *nuevos = realloc(estado->soles_tablero,
            nueva_capacidad * sizeof(*nuevos));

        if (nuevos == NULL) {
            return;
        }

        estado->soles_tablero = nuevos;
        estado->capacidad_soles = nueva_capacidad;
    }

    Sol *sol = &estado->soles_tablero[estado->cantidad_soles];

    sol->posicion_x = posicion_x;
    sol->posicion_y = posicion_y;
    sol->destino_y = destino_y;
    sol->valor = cantidad;

    estado->cantidad_soles++;
}

//se le asignan las vidas a cada planta y zombi
void inicializar_vidas(Mapa *mapa, Config *config) {
    for (int i = 0; i < mapa->filas; i++) {
        for (int j = 0; j < mapa->columnas; j++) {
            if (mapa->celdas[i][j] == ZOMBIE) {
                mapa->vidas[i][j] = config->vida_zombie;
            }
            else if (mapa->celdas[i][j] == FLAG_ZOMBIE) {
                mapa->vidas[i][j] = config->vida_Flag_zombie;
            }
            else if (mapa->celdas[i][j] == GIRASOL) {
                mapa->vidas[i][j] = config->vida_girasol;
            }
            else if (mapa->celdas[i][j] == LANZAGUISANTES) {
                mapa->vidas[i][j] = config->vida_lanzaguisantes;
            }
            else if (mapa->celdas[i][j] == NUEZ) {
                mapa->vidas[i][j] = config->vida_nuez;
            }
        }
    }
}

void mover_zombies(Mapa *mapa, Config *config, EstadoJuego *estado) {
    time_t ahora = time(NULL);

    int mover_zombie = difftime(ahora, estado->ultimo_movimiento_zombie)
                       >= config->velocidad_zombie;
    int mover_flag = difftime(ahora, estado->ultimo_movimiento_flag)
                     >= config->velocidad_flag_zombie;

    for (int i = 0; i < mapa->filas; i++) {
        for (int j = 0; j < mapa->columnas; j++) {
            int tipo = mapa->celdas[i][j];

            if ((tipo == ZOMBIE && mover_zombie) ||
                (tipo == FLAG_ZOMBIE && mover_flag)) {
                if (j > 0) {
                    if (mapa->celdas[i][j - 1] == PASTO) {
                        mapa->celdas[i][j - 1] = tipo;
                        mapa->vidas[i][j - 1] = mapa->vidas[i][j];
                        mapa->celdas[i][j] = PASTO;
                        mapa->vidas[i][j] = 0;
                    }
                    else if (mapa->celdas[i][j - 1] == GIRASOL ||
                             mapa->celdas[i][j - 1] == LANZAGUISANTES ||
                             mapa->celdas[i][j - 1] == NUEZ) {
                        mapa->vidas[i][j - 1]--;

                        if (mapa->vidas[i][j - 1] <= 0) {
                            mapa->celdas[i][j - 1] = PASTO;
                            mapa->vidas[i][j - 1] = 0;
                        }
                    }
                }
            }
        }
    }

    if (mover_zombie) {
        estado->ultimo_movimiento_zombie = ahora;
    }

    if (mover_flag) {
        estado->ultimo_movimiento_flag = ahora;
    }
}

void disparar_lanzaguisantes(Mapa *mapa, Config *config, EstadoJuego *estado) {
    time_t ahora = time(NULL);

    if (difftime(ahora, estado->ultimo_disparo) < config->frecuencia_disparo) {
        return;
    }

    estado->ultimo_disparo = ahora;

    for (int i = 0; i < mapa->filas; i++) {
        for (int j = 0; j < mapa->columnas; j++) {
            if (mapa->celdas[i][j] == LANZAGUISANTES) {
                for (int k = j + 1; k < mapa->columnas; k++) {
                    if (mapa->celdas[i][k] == ZOMBIE ||
                        mapa->celdas[i][k] == FLAG_ZOMBIE) {

                        if (estado->cantidad_proyectiles ==
                            estado->capacidad_proyectiles) {
                            size_t nueva_capacidad =
                                estado->capacidad_proyectiles == 0
                                ? 8 : estado->capacidad_proyectiles * 2;

                            Proyectil *nuevos = realloc(estado->proyectiles,
                                nueva_capacidad * sizeof(*nuevos));

                            if (nuevos != NULL) {
                                estado->proyectiles = nuevos;
                                estado->capacidad_proyectiles =
                                    nueva_capacidad;
                            }
                        }

                        if (estado->cantidad_proyectiles <
                            estado->capacidad_proyectiles) {
                            Proyectil *proyectil =
                                &estado->proyectiles[
                                    estado->cantidad_proyectiles++
                                ];

                            proyectil->fila = i;
                            proyectil->columna = j + 0.70;
                        }

                        break;
                    }
                }
            }
        }
    }
}

static void actualizar_proyectiles(Mapa *mapa, EstadoJuego *estado) {
    Uint64 ahora = SDL_GetTicks();

    double delta = estado->ultimo_update_proyectiles == 0 ? 0.0 :
        (ahora - estado->ultimo_update_proyectiles) / 1000.0;

    estado->ultimo_update_proyectiles = ahora;

    //evitar saltos grandes si el juego quedó pausado
    if (delta > 0.1) {
        delta = 0.1;
    }

    size_t i = 0;

    while (i < estado->cantidad_proyectiles) {
        Proyectil *proyectil = &estado->proyectiles[i];
        double columna_anterior = proyectil->columna;

        proyectil->columna += VELOCIDAD_PROYECTIL * delta;

        int impacto = 0;

        if (proyectil->fila >= 0 && proyectil->fila < mapa->filas) {
            int inicio = (int)columna_anterior;
            int fin = (int)proyectil->columna;

            if (inicio < 0) {
                inicio = 0;
            }

            if (fin >= mapa->columnas) {
                fin = mapa->columnas - 1;
            }

            for (int columna = inicio; columna <= fin; columna++) {
                int tipo = mapa->celdas[proyectil->fila][columna];

                if ((tipo == ZOMBIE || tipo == FLAG_ZOMBIE) &&
                    proyectil->columna >= columna &&
                    columna_anterior <= columna + 1.0) {

                    mapa->vidas[proyectil->fila][columna]--;

                    if (mapa->vidas[proyectil->fila][columna] <= 0) {
                        mapa->celdas[proyectil->fila][columna] = PASTO;
                        mapa->vidas[proyectil->fila][columna] = 0;
                    }

                    impacto = 1;
                    break;
                }
            }
        }

        if (impacto || proyectil->columna >= mapa->columnas) {
            estado->proyectiles[i] =
                estado->proyectiles[estado->cantidad_proyectiles - 1];

            estado->cantidad_proyectiles--;
        }
        else {
            i++;
        }
    }
}

void liberar_proyectiles(EstadoJuego *estado) {
    free(estado->proyectiles);

    estado->proyectiles = NULL;
    estado->cantidad_proyectiles = 0;
    estado->capacidad_proyectiles = 0;
}

//actualizar la caída de los soles
void actualizar_soles(EstadoJuego *estado) {
    Uint64 ahora = SDL_GetTicks();

    double delta = estado->ultimo_update_soles == 0 ? 0.0 :
        (ahora - estado->ultimo_update_soles) / 1000.0;

    estado->ultimo_update_soles = ahora;

    if (delta > 0.1) {
        delta = 0.1;
    }

    for (size_t i = 0; i < estado->cantidad_soles; i++) {
        Sol *sol = &estado->soles_tablero[i];

        if (sol->posicion_y < sol->destino_y) {
            sol->posicion_y += VELOCIDAD_SOL * delta;

            if (sol->posicion_y > sol->destino_y) {
                sol->posicion_y = sol->destino_y;
            }
        }
    }
}

//recoger soles haciendo clic
void recoger_soles(EstadoJuego *estado, int *soles,
                   float posicion_x, float posicion_y) {
    size_t i = 0;

    while (i < estado->cantidad_soles) {
        Sol *sol = &estado->soles_tablero[i];

        float diferencia_x = posicion_x - sol->posicion_x;
        float diferencia_y = posicion_y - sol->posicion_y;

        if (diferencia_x * diferencia_x +
            diferencia_y * diferencia_y <= 23.0f * 23.0f) {

            *soles += sol->valor;

            //reemplazar el sol recogido por el último
            estado->soles_tablero[i] =
                estado->soles_tablero[estado->cantidad_soles - 1];

            estado->cantidad_soles--;
        }
        else {
            i++;
        }
    }
}

//liberar la memoria de los soles
void liberar_soles(EstadoJuego *estado) {
    free(estado->soles_tablero);

    estado->soles_tablero = NULL;
    estado->cantidad_soles = 0;
    estado->capacidad_soles = 0;
}

int zombi_en_casa(Mapa *mapa) {
    for (int i = 0; i < mapa->filas; i++) {
        if (mapa->celdas[i][0] == ZOMBIE ||
            mapa->celdas[i][0] == FLAG_ZOMBIE) {
            return 1;
        }
    }

    return 0;
}

int colocar_planta(Mapa *mapa, Config *config, int *soles, int tipo_planta,
                   int fila, int columna, EstadoJuego *estado) {
    if (estado->fase == TERMINADO) {
        return 0;
    }

    //comprobar que exista la posición
    if (fila < 0 || fila >= mapa->filas ||
        columna < 0 || columna >= mapa->columnas) {
        return 0;
    }

    //comprobar que la posición esté libre
    if (mapa->celdas[fila][columna] != PASTO) {
        return 0;
    }

    //obtener el costo de la planta
    int costo;

    if (tipo_planta == GIRASOL) {
        costo = config->costo_girasol;
    }
    else if (tipo_planta == LANZAGUISANTES) {
        costo = config->costo_lanzaguisantes;
    }
    else if (tipo_planta == NUEZ) {
        costo = config->costo_nuez;
    }
    else if (tipo_planta == PIMENTON) {
        costo = config->costo_pimenton;
    }
    else {
        return 0;
    }

    if (*soles < costo) {
        return 0;
    }

    *soles -= costo;
    mapa->celdas[fila][columna] = tipo_planta;

    if (tipo_planta == GIRASOL) {
        mapa->vidas[fila][columna] = config->vida_girasol;
    }
    else if (tipo_planta == LANZAGUISANTES) {
        mapa->vidas[fila][columna] = config->vida_lanzaguisantes;
    }
    else if (tipo_planta == NUEZ) {
        mapa->vidas[fila][columna] = config->vida_nuez;
    }

    if (tipo_planta == PIMENTON) {
        for (int j = 0; j < mapa->columnas; j++) {
            if (mapa->celdas[fila][j] == ZOMBIE ||
                mapa->celdas[fila][j] == FLAG_ZOMBIE) {
                mapa->celdas[fila][j] = PASTO;
                mapa->vidas[fila][j] = 0;
            }
        }

        //el pimentón es de un solo uso
        mapa->celdas[fila][columna] = PASTO;
        mapa->vidas[fila][columna] = 0;
    }

    return 1;
}

void inicializar_estado_juego(EstadoJuego *estado, Config *config) {
    estado->fase = PREPARACION;
    estado->oleada_actual = 0;
    estado->tiempo_restante = config->tiempo_preparacion;

    estado->ultimo_tick = time(NULL);
    estado->ultimo_movimiento_zombie = time(NULL);
    estado->ultimo_movimiento_flag = time(NULL);
    estado->ultimo_disparo = time(NULL);
    estado->ultima_generacion_soles = time(NULL);
    estado->ultimo_danio_casa = time(NULL);

    estado->zombies_basicos_pendientes = 0;
    estado->zombies_bandera_pendientes = 0;
    estado->ultima_generacion_zombie = time(NULL);
    estado->ultima_generacion_soles_girasol = time(NULL);

    estado->proyectiles = NULL;
    estado->cantidad_proyectiles = 0;
    estado->capacidad_proyectiles = 0;
    estado->ultimo_update_proyectiles = 0;

    estado->soles_tablero = NULL;
    estado->cantidad_soles = 0;
    estado->capacidad_soles = 0;
    estado->ultimo_update_soles = 0;
}

void actualizar_tiempo(EstadoJuego *estado) {
    if (estado->fase != PREPARACION &&
        estado->fase != DESCANSO) {
        return;
    }

    time_t ahora = time(NULL);

    int segundos = (int)difftime(ahora, estado->ultimo_tick);

    if (segundos >= 1) {
        estado->tiempo_restante -= segundos;
        estado->ultimo_tick = ahora;
    }

    if (estado->tiempo_restante <= 0) {
        estado->tiempo_restante = 0;
        estado->fase = OLEADA;
        estado->oleada_actual++;
        estado->ultimo_tick = time(NULL);

        preparar_oleada(estado);
    }
}

void finalizar_oleada(EstadoJuego *estado, Config *config) {
    if (estado->oleada_actual >= config->oleadas_max) {
        estado->fase = TERMINADO;
        return;
    }

    estado->fase = DESCANSO;
    estado->tiempo_restante = config->tiempo_descanso;
    estado->ultimo_tick = time(NULL);
}

int quedan_zombies(Mapa *mapa) {
    for (int i = 0; i < mapa->filas; i++) {
        for (int j = mapa->columnas - 1; j >= 0; j--) {
            if (mapa->celdas[i][j] == ZOMBIE ||
                mapa->celdas[i][j] == FLAG_ZOMBIE) {
                return 1;
            }
        }
    }

    return 0;
}

int posiciones_disponibles(Mapa *mapa) {
    int columna = mapa->columnas - 1;
    int disponibles = 0;

    for (int i = 0; i < mapa->filas; i++) {
        if (mapa->celdas[i][columna] == PASTO) {
            disponibles++;
        }
    }

    return disponibles;
}

//preparar la cantidad de zombis de cada oleada
void preparar_oleada(EstadoJuego *estado) {
    estado->zombies_basicos_pendientes = estado->oleada_actual + 1;
    estado->zombies_bandera_pendientes = estado->oleada_actual / 2;

    estado->ultima_generacion_zombie = time(NULL);
}

void actualizar_juego(Mapa *mapa, Config *config, EstadoJuego *estado,
                      int *soles, int *vida_casa) {
    actualizar_tiempo(estado);

    if (estado->fase == TERMINADO) {
        return;
    }

    generar_soles(mapa, config, soles, estado);
    actualizar_soles(estado);

    if (estado->fase == OLEADA) {
        actualizar_proyectiles(mapa, estado);
        generar_zombie_intervalo(mapa, config, estado);
        mover_zombies(mapa, config, estado);
        disparar_lanzaguisantes(mapa, config, estado);

        if (zombi_en_casa(mapa) == 1) {
            time_t ahora = time(NULL);

            if (difftime(ahora, estado->ultimo_danio_casa) >= 1) {
                (*vida_casa)--;
                estado->ultimo_danio_casa = ahora;

                if (*vida_casa <= 0) {
                    *vida_casa = 0;
                    estado->fase = TERMINADO;
                    return;
                }
            }
        }

        if (estado->zombies_basicos_pendientes == 0 &&
            estado->zombies_bandera_pendientes == 0 &&
            quedan_zombies(mapa) == 0) {
            finalizar_oleada(estado, config);
        }
    }
}

//generar soles en el tablero
void generar_soles(Mapa *mapa, Config *config, int *soles, EstadoJuego *estado) {
    time_t ahora = time(NULL);

    //la cantidad de soles se suma al recogerlos, no al generarlos
    (void)soles;

    //generación de soles base
    if (difftime(ahora, estado->ultima_generacion_soles)
        >= config->frecuencia_soles_base) {

        float ancho_tablero = mapa->columnas * TAMANO_CELDA;
        float alto_tablero = mapa->filas * TAMANO_CELDA;

        float posicion_x = 20.0f +
            (float)(rand() % (int)(ancho_tablero - 40.0f));

        float destino_y = 20.0f +
            (float)(rand() % (int)(alto_tablero - 40.0f));

        agregar_sol(estado, posicion_x, -25.0f,
            destino_y, config->soles_por_generacion);

        estado->ultima_generacion_soles = ahora;
    }

    //generación de soles de los girasoles
    if (difftime(ahora, estado->ultima_generacion_soles_girasol)
        >= config->frecuencia_soles_girasol) {

        for (int i = 0; i < mapa->filas; i++) {
            for (int j = 0; j < mapa->columnas; j++) {
                if (mapa->celdas[i][j] == GIRASOL) {
                    float posicion_x = j * TAMANO_CELDA +
                        TAMANO_CELDA * 0.5f;

                    float posicion_y = i * TAMANO_CELDA + 15.0f;

                    float destino_y = i * TAMANO_CELDA +
                        TAMANO_CELDA * 0.55f;

                    agregar_sol(estado, posicion_x, posicion_y,
                        destino_y, config->soles_por_girasol);
                }
            }
        }

        estado->ultima_generacion_soles_girasol = ahora;
    }
}

void generar_zombie_intervalo(Mapa *mapa, Config *config, EstadoJuego *estado) {
    time_t ahora = time(NULL);

    //comprobar si quedan zombis por generar
    if (estado->zombies_basicos_pendientes == 0 &&
        estado->zombies_bandera_pendientes == 0) {
        return;
    }

    //comprobar si ya pasó el intervalo
    if (difftime(ahora, estado->ultima_generacion_zombie)
        < config->frecuencia_generacion_zombie) {
        return;
    }

    int columna = mapa->columnas - 1;
    int cantidad_filas_libres = 0;

    //contar las filas libres de la última columna
    for (int fila = 0; fila < mapa->filas; fila++) {
        if (mapa->celdas[fila][columna] == PASTO) {
            cantidad_filas_libres++;
        }
    }

    //comprobar si hay espacio para generar otro zombi
    if (cantidad_filas_libres == 0) {
        return;
    }

    //elegir una fila libre al azar
    int posicion_aleatoria = rand() % cantidad_filas_libres;
    int fila_elegida = -1;

    for (int fila = 0; fila < mapa->filas; fila++) {
        if (mapa->celdas[fila][columna] == PASTO) {
            if (posicion_aleatoria == 0) {
                fila_elegida = fila;
                break;
            }

            posicion_aleatoria--;
        }
    }

    //generar el tipo de zombi correspondiente
    if (estado->zombies_basicos_pendientes > 0) {
        mapa->celdas[fila_elegida][columna] = ZOMBIE;
        mapa->vidas[fila_elegida][columna] = config->vida_zombie;
        estado->zombies_basicos_pendientes--;
    }
    else {
        mapa->celdas[fila_elegida][columna] = FLAG_ZOMBIE;
        mapa->vidas[fila_elegida][columna] = config->vida_Flag_zombie;
        estado->zombies_bandera_pendientes--;
    }

    estado->ultima_generacion_zombie = ahora;
}