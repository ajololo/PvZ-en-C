#ifndef VISUALS
#define VISUALS

#include <stdlib.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3/SDL_audio.h>
#include "Tarea1.h"
#include "Tarea2.h"

#define TAM_PIX 128

// 
typedef struct {
    SDL_Window *window;
    SDL_Renderer *render;
    SDL_Texture *cesped1, *cesped2, *girasol, *lanzag, *nuez, *pimenton, *zombie, *zombie_flag, *jugador;
    SDL_Texture *prev_girasol, *prev_lanzag, *prev_nuez, *prev_pimenton;
    SDL_AudioStream *stream;
    Uint8 *buf;
    Uint32 len;
    int pos_x, pos_y, planta_prev;
} Visuals;

int menu(Mapa*);

SDL_Texture *cargarImagen(SDL_Renderer*, char*);

void movimientos(Mapa*, SDL_Event, int*, int*);

int iniciar_vis(Visuals*, Mapa*);

int eventos_vis(Visuals*, Mapa*, Config*, EstadoJuego*, int*);

void dibujar_vis(Visuals*, Mapa*);

void cerrar_vis(Visuals*);

#endif
