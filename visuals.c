#include "visuals.h"

SDL_Texture *cargarImagen(SDL_Renderer *render, char *nombre_archivo) {
    SDL_Texture *sprite = IMG_LoadTexture(render, nombre_archivo);

    if(sprite == NULL)
        SDL_Log("Error: %s. No se pudo cargar %s", SDL_GetError(), nombre_archivo);
    
    return sprite;
}

void movimientos(Mapa *mapa, SDL_Event event, int *x, int *y) {
    if(event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        int Npos_x = *x;
        int Npos_y = *y;
        if(event.key.scancode == SDL_SCANCODE_UP)
            Npos_y--;
        else if(event.key.scancode == SDL_SCANCODE_RIGHT)
            Npos_x++;
        else if(event.key.scancode == SDL_SCANCODE_DOWN)
            Npos_y++;
        else if(event.key.scancode == SDL_SCANCODE_LEFT)
            Npos_x--;
        
        if(Npos_x >= 0 && Npos_x < mapa->columnas && Npos_y >= 0 && Npos_y < mapa->filas) {
            *x = Npos_x;
            *y = Npos_y;
        }
    }
}

int menu(Mapa *mapa) {
    SDL_Window *window = NULL;
    SDL_Renderer *render = NULL;

    if(!SDL_Init(SDL_INIT_VIDEO) || !SDL_Init(SDL_INIT_AUDIO)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    if(!SDL_CreateWindowAndRenderer("Menú", mapa->columnas * TAM_PIX, mapa->filas * TAM_PIX, 0, &window, &render)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Texture *menu1 = cargarImagen(render, "Imágenes/menu1.png");
    SDL_Texture *menu2 = cargarImagen(render, "Imágenes/menu2.png");

    if(!menu1 || !menu2) {
        SDL_DestroyRenderer(render);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    unsigned char *buf = NULL;
    unsigned int len = 0;
    SDL_AudioSpec specs; // Struct que guarda la frecuencia del audio, el peso, y demás características que se deben tomar en cuenta para que este se reproduzca y suene "bien"
    if(!SDL_LoadWAV("Sonidos/musica_menu.wav", &specs, &buf, &len)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &specs, NULL, NULL); 
    if(stream == NULL) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    if(!SDL_PutAudioStreamData(stream, buf, len)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Al inicializar el stream de audio, este viene en pausa por defecto, por lo que debemos quitársela 
    SDL_ResumeAudioStreamDevice(stream);

    char estado = 1;
    while(estado == 1 || estado == 2) {
        // Mantiene la música reproduciéndose en bucle
        if(SDL_GetAudioStreamQueued(stream) < len)
           SDL_PutAudioStreamData(stream, buf, len);
        
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type == SDL_EVENT_QUIT) {
                SDL_free(buf);
                SDL_DestroyAudioStream(stream);
                SDL_DestroyTexture(menu1);
                SDL_DestroyTexture(menu2);
                SDL_DestroyRenderer(render);
                SDL_DestroyWindow(window);
                SDL_Quit();
                return 1;
            }

            if(event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                if(event.key.scancode == SDL_SCANCODE_ESCAPE)
                    return 2;
                else if(event.key.scancode == SDL_SCANCODE_SPACE)
                    estado++;
            }
        }

        SDL_RenderClear(render);
        if(estado == 1) {
                SDL_FRect rMenu1 = {0, 0, mapa->columnas * TAM_PIX, mapa->filas * TAM_PIX};
                SDL_RenderTexture(render, menu1, NULL, &rMenu1);
            }
            else if(estado == 2) {
                SDL_FRect rMenu2 = {0, 0, mapa->columnas * TAM_PIX, mapa->filas * TAM_PIX};
                SDL_RenderTexture(render, menu2, NULL, &rMenu2);
            }

        SDL_RenderPresent(render);
        SDL_Delay(16);
    }

    SDL_free(buf);
    SDL_DestroyAudioStream(stream);
    SDL_DestroyTexture(menu1);
    SDL_DestroyTexture(menu2);
    SDL_DestroyRenderer(render);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

int iniciar_vis(Visuals *v, Mapa *mapa) {
    v->pos_x = 0;
    v->pos_y = 0;
    v->planta_prev = 0;

    v->window = NULL;
    v->render = NULL;

    if(!SDL_Init(SDL_INIT_VIDEO) || !SDL_Init(SDL_INIT_AUDIO)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    if(!SDL_CreateWindowAndRenderer("Jardín", mapa->columnas * TAM_PIX, mapa->filas * TAM_PIX, 0, &v->window, &v->render)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    v->cesped1 = cargarImagen(v->render, "Imágenes/cesped1.png");
    v->cesped2 = cargarImagen(v->render, "Imágenes/cesped2.png");
    v->girasol = cargarImagen(v->render, "Imágenes/girasol.png");
    v->lanzag = cargarImagen(v->render, "Imágenes/lanzag.png");
    v->nuez = cargarImagen(v->render, "Imágenes/nuez.png");
    v->pimenton = cargarImagen(v->render, "Imágenes/chile.png");
    v->zombie = cargarImagen(v->render, "Imágenes/zombie.png");
    v->zombie_flag = cargarImagen(v->render, "Imágenes/zombie_flag.png");
    v->jugador = cargarImagen(v->render, "Imágenes/jugador.png");
    v->prev_girasol = cargarImagen(v->render, "Imágenes/p_girasol.png");
    v->prev_lanzag = cargarImagen(v->render, "Imágenes/p_lanzag.png");
    v->prev_nuez = cargarImagen(v->render, "Imágenes/p_nuez.png");
    v->prev_pimenton = cargarImagen(v->render, "Imágenes/p_chile.png");

    if(!v->cesped1 || !v->cesped2 || !v->girasol || !v->lanzag || !v->nuez || !v->pimenton || 
        !v->zombie || !v->zombie_flag || !v->jugador || !v->prev_girasol || !v->prev_lanzag || 
        !v->prev_nuez || !v->prev_pimenton) {
        SDL_DestroyRenderer(v->render);
        SDL_DestroyWindow(v->window);
        SDL_Quit();
        return 1;
    }

    v->buf = NULL;
    v->len = 0;
    SDL_AudioSpec specs;
    if(!SDL_LoadWAV("Sonidos/musica.wav", &specs, &v->buf, &v->len)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    v->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &specs, NULL, NULL); 
    if(v->stream == NULL) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    if(!SDL_PutAudioStreamData(v->stream, v->buf, v->len)) {
        SDL_Log("Error: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_ResumeAudioStreamDevice(v->stream);
    return 0;
}

int eventos_vis(Visuals *v, Mapa *mapa, Config *config, EstadoJuego *estado, int *soles) {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        if(event.type == SDL_EVENT_QUIT)
                return 0;
        movimientos(mapa, event, &v->pos_x, &v->pos_y);

        // Al presionar Z, X, o C, podemos previsualizar qué planta podemos colocar en la casilla seleccionada
        if(event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
            if(event.key.scancode == SDL_SCANCODE_Z) {
                if(v->planta_prev != 1)
                    v->planta_prev = 1;
                else
                    v->planta_prev = 0;
            }
            else if(event.key.scancode == SDL_SCANCODE_X) {
                if(v->planta_prev != 2)
                    v->planta_prev = 2;
                else
                    v->planta_prev = 0;
            }
            else if(event.key.scancode == SDL_SCANCODE_C) {
                if(v->planta_prev != 3)
                    v->planta_prev = 3;
                else
                    v->planta_prev = 0;
            }
            else if(event.key.scancode == SDL_SCANCODE_V) {
                if(v->planta_prev != 4)
                    v->planta_prev = 4;
                else
                    v->planta_prev = 0;
            }
            else if(event.key.scancode == SDL_SCANCODE_SPACE && v->planta_prev != 0)
                colocar_planta(mapa, config, soles, v->planta_prev, v->pos_y, v->pos_x, estado);
        }
    }
    return 1;
}

void dibujar_vis(Visuals *v, Mapa *mapa) {
    if(SDL_GetAudioStreamQueued(v->stream) < v->len)
       SDL_PutAudioStreamData(v->stream, v->buf, v->len);

    // Renderizamos las imágenes del césped de fondo
    for(int i = 0; i < mapa->filas; i++) {
        for(int j = 0; j < mapa->columnas; j++) {
            if(j % 2 == 0) {
                SDL_FRect rCesped1 = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->cesped1, NULL, &rCesped1);
            }
            else {
                SDL_FRect rCesped2 = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->cesped2, NULL, &rCesped2);
            }
        }
    }

    // Renderizamos las imágenes que la matriz indique
    for(int i = 0; i < mapa->filas; i++) {
        for(int j = 0; j < mapa->columnas; j++) {
           if(mapa->celdas[i][j] == GIRASOL) {
            SDL_FRect rGirasol = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
            SDL_RenderTexture(v->render, v->girasol, NULL, &rGirasol);
            }
            else if(mapa->celdas[i][j] == LANZAGUISANTES) {
                SDL_FRect rLanzag = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->lanzag, NULL, &rLanzag);
            }
            else if(mapa->celdas[i][j] == NUEZ) {
                SDL_FRect rNuez = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->nuez, NULL, &rNuez);
            }
            else if(mapa->celdas[i][j] == PIMENTON) {
                SDL_FRect rPimenton = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->pimenton, NULL, &rPimenton);
            }
            else if(mapa->celdas[i][j] == ZOMBIE) {
                SDL_FRect rZombie = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->zombie, NULL, &rZombie);
            }
            else if(mapa->celdas[i][j] == FLAG_ZOMBIE) {
                SDL_FRect rZombieF = {j * TAM_PIX, i * TAM_PIX, TAM_PIX, TAM_PIX};
                SDL_RenderTexture(v->render, v->zombie_flag, NULL, &rZombieF);
            }
        }
    }
    SDL_Texture *cursores[5] = {v->jugador, v->prev_girasol, v->prev_lanzag, v->prev_nuez, v->prev_pimenton};
    SDL_FRect rJugador = {v->pos_x * TAM_PIX, v->pos_y * TAM_PIX, TAM_PIX, TAM_PIX};
    SDL_RenderTexture(v->render, cursores[v->planta_prev], NULL, &rJugador);

    SDL_RenderPresent(v->render);    
}

void cerrar_vis(Visuals *v) {
    SDL_free(v->buf);
    SDL_DestroyAudioStream(v->stream);
    SDL_DestroyTexture(v->cesped1);
    SDL_DestroyTexture(v->cesped2);
    SDL_DestroyTexture(v->jugador);
    SDL_DestroyTexture(v->girasol);
    SDL_DestroyTexture(v->zombie);
    SDL_DestroyTexture(v->zombie_flag);
    SDL_DestroyTexture(v->lanzag);
    SDL_DestroyTexture(v->nuez);
    SDL_DestroyTexture(v->pimenton);
    SDL_DestroyTexture(v->prev_lanzag);
    SDL_DestroyTexture(v->prev_girasol);
    SDL_DestroyTexture(v->prev_nuez);
    SDL_DestroyTexture(v->prev_pimenton);
    SDL_DestroyRenderer(v->render);
    SDL_DestroyWindow(v->window);
    SDL_Quit();
}