#ifndef VISUALS_H
#define VISUALS_H

#include <stdlib.h>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_audio.h>
#include "Tarea1.h"
#include "Tarea2.h"

#define TAM_PIX 128
#define ALTO_INTERFAZ 70
#define ALTO_PANEL_PLANTAS 78

typedef struct {
    SDL_Window *window;
    SDL_Renderer *render;
    SDL_Texture *cesped1, *cesped2, *girasol, *lanzag, *nuez;
    SDL_Texture *pimenton, *zombie, *zombie_flag, *jugador;
    SDL_Texture *prev_girasol, *prev_lanzag, *prev_nuez, *prev_pimenton;
    SDL_Texture *guisante;
    SDL_AudioStream *stream;
    Uint8 *datos_audio;
    Uint32 longitud_audio;
    int columna, fila, planta_prev;

    //datos para los efectos visuales
    int *vidas_anterior;
    int *celdas_anterior;
    Uint64 *tiempo_danio;
    int cantidad_celdas;
    int cantidad_proyectiles_anterior;
    Uint64 destello_disparo;
} Visuals;

//funciones
int menu(Mapa *mapa);
SDL_Texture *cargarImagen(SDL_Renderer *render, char *nombre_archivo);
void movimientos(Mapa *mapa, SDL_Event evento, int *fila, int *columna);
int iniciar_vis(Visuals *visuales, Mapa *mapa);
int eventos_vis(Visuals *visuales, Mapa *mapa, Config *config,
                EstadoJuego *estado, int *soles, int *vida_casa);
void dibujar_vis(Visuals *visuales, Mapa *mapa, EstadoJuego *estado,
                 Config *config, int soles, int vida_casa);
void cerrar_vis(Visuals *visuales);

#endif
