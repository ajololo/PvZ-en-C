#ifndef PARTIDA_H
#define PARTIDA_H

#include "Tarea2.h"

int guardar_partida(const char *nombre_archivo, Mapa *mapa,
                    EstadoJuego *estado, int soles, int vida_casa);
int cargar_partida(const char *nombre_archivo, Mapa *mapa,
                   EstadoJuego *estado, int *soles, int *vida_casa);

#endif
