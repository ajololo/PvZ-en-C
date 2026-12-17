#include "visuals.h"
#include "partida.h"
#include <stdio.h>
#include <string.h>

//cargar una imagen
SDL_Texture *cargarImagen(SDL_Renderer *render, char *nombre_archivo) {
    SDL_Texture *sprite = IMG_LoadTexture(render, nombre_archivo);

    if (sprite == NULL)
        SDL_Log("Error: %s. No se pudo cargar %s",
                SDL_GetError(), nombre_archivo);

    return sprite;
}

//mover el cursor por el tablero
void movimientos(Mapa *mapa, SDL_Event evento, int *fila, int *columna) {
    if (evento.type == SDL_EVENT_KEY_DOWN && !evento.key.repeat) {
        int nueva_fila = *fila;
        int nueva_columna = *columna;

        if (evento.key.scancode == SDL_SCANCODE_UP)
            nueva_fila--;
        else if (evento.key.scancode == SDL_SCANCODE_RIGHT)
            nueva_columna++;
        else if (evento.key.scancode == SDL_SCANCODE_DOWN)
            nueva_fila++;
        else if (evento.key.scancode == SDL_SCANCODE_LEFT)
            nueva_columna--;

        if (nueva_columna >= 0 && nueva_columna < mapa->columnas &&
            nueva_fila >= 0 && nueva_fila < mapa->filas) {
            *fila = nueva_fila;
            *columna = nueva_columna;
        }
    }
}

//calcular un movimiento vertical suave
static int calcular_movimiento(Uint64 tiempo, int desfase,
                               int periodo, int altura) {
    int fase = (int)(((tiempo + desfase) % periodo) * 8 / periodo);

    if (fase <= 4)
        return fase * altura / 4;

    return (8 - fase) * altura / 4;
}

//dibujar un circulo relleno
static void dibujar_circulo(SDL_Renderer *render, int centro_x,
                            int centro_y, int radio) {
    for (int desplazamiento_y = -radio;
         desplazamiento_y <= radio; desplazamiento_y++) {
        int ancho = radio;

        while (ancho * ancho +
               desplazamiento_y * desplazamiento_y > radio * radio) {
            ancho--;
        }

        SDL_RenderLine(render,
            (float)(centro_x - ancho), (float)(centro_y + desplazamiento_y),
            (float)(centro_x + ancho), (float)(centro_y + desplazamiento_y));
    }
}

//dibujar una sombra ovalada
static void dibujar_sombra(SDL_Renderer *render, int centro_x,
                           int centro_y, int ancho, int alto) {
    for (int desplazamiento_y = -alto;
         desplazamiento_y <= alto; desplazamiento_y++) {
        int ancho_linea = ancho;

        while ((ancho_linea * ancho_linea * alto * alto) +
               (desplazamiento_y * desplazamiento_y * ancho * ancho) >
               (ancho * ancho * alto * alto)) {
            ancho_linea--;
        }

        SDL_RenderLine(render,
            (float)(centro_x - ancho_linea), (float)(centro_y + desplazamiento_y),
            (float)(centro_x + ancho_linea), (float)(centro_y + desplazamiento_y));
    }
}

//dibujar un sol
static void dibujar_sol(SDL_Renderer *render, float posicion_x,
                        float posicion_y) {
    SDL_SetRenderDrawColor(render, 120, 80, 15, 255);
    dibujar_circulo(render, (int)posicion_x + 2, (int)posicion_y + 3, 17);

    SDL_SetRenderDrawColor(render, 245, 145, 20, 255);
    int inicio_x[8] = {0, 12, 17, 12, 0, -12, -17, -12};
    int inicio_y[8] = {-17, -12, 0, 12, 17, 12, 0, -12};
    int final_x[8] = {0, 16, 23, 16, 0, -16, -23, -16};
    int final_y[8] = {-23, -16, 0, 16, 23, 16, 0, -16};

    for (int i = 0; i < 8; i++) {
        SDL_RenderLine(render, posicion_x + inicio_x[i],
            posicion_y + inicio_y[i], posicion_x + final_x[i],
            posicion_y + final_y[i]);
    }

    SDL_SetRenderDrawColor(render, 205, 120, 15, 255);
    dibujar_circulo(render, (int)posicion_x, (int)posicion_y, 16);
    SDL_SetRenderDrawColor(render, 255, 195, 35, 255);
    dibujar_circulo(render, (int)posicion_x, (int)posicion_y, 13);
    SDL_SetRenderDrawColor(render, 255, 225, 85, 255);
    dibujar_circulo(render, (int)posicion_x, (int)posicion_y, 9);
    SDL_SetRenderDrawColor(render, 255, 250, 190, 255);
    dibujar_circulo(render, (int)posicion_x - 4, (int)posicion_y - 4, 3);
}

//dibujar un guisante con una pequeña estela
static void dibujar_guisante(SDL_Renderer *render, float posicion_x,
                             float posicion_y) {
    SDL_SetRenderDrawColor(render, 45, 130, 45, 130);
    SDL_RenderLine(render, posicion_x - 19, posicion_y,
                   posicion_x - 10, posicion_y);

    SDL_SetRenderDrawColor(render, 20, 65, 20, 255);
    dibujar_circulo(render, (int)posicion_x + 2, (int)posicion_y + 3, 14);
    SDL_SetRenderDrawColor(render, 25, 95, 30, 255);
    dibujar_circulo(render, (int)posicion_x, (int)posicion_y, 13);
    SDL_SetRenderDrawColor(render, 80, 195, 55, 255);
    dibujar_circulo(render, (int)posicion_x, (int)posicion_y, 10);
    SDL_SetRenderDrawColor(render, 175, 245, 120, 255);
    SDL_FRect brillo = {posicion_x - 5, posicion_y - 6, 6, 4};
    SDL_RenderFillRect(render, &brillo);
}

//dibujar un panel de la interfaz superior
static void dibujar_panel(SDL_Renderer *render, int posicion_x,
                          int ancho, const char *titulo) {
    SDL_FRect sombra = {(float)posicion_x, 11, (float)ancho, 51};
    SDL_FRect panel = {(float)posicion_x, 8, (float)ancho, 51};
    SDL_FRect detalle = {(float)posicion_x + 5, 12, (float)ancho - 10, 3};

    SDL_SetRenderDrawColor(render, 15, 35, 20, 255);
    SDL_RenderFillRect(render, &sombra);
    SDL_SetRenderDrawColor(render, 64, 99, 48, 255);
    SDL_RenderFillRect(render, &panel);
    SDL_SetRenderDrawColor(render, 105, 143, 70, 255);
    SDL_RenderRect(render, &panel);
    SDL_SetRenderDrawColor(render, 145, 174, 91, 255);
    SDL_RenderFillRect(render, &detalle);
    SDL_SetRenderDrawColor(render, 220, 230, 190, 255);
    SDL_RenderDebugText(render, posicion_x + 12, 20, titulo);
}

//dibujar la interfaz superior
static void dibujar_interfaz(SDL_Renderer *render, Mapa *mapa,
                             EstadoJuego *estado, Config *config,
                             int soles, int vida_casa) {
    int ancho_tablero = mapa->columnas * TAM_PIX;
    int ancho_panel = ancho_tablero / 4;
    SDL_FRect fondo = {0, 0, (float)ancho_tablero, ALTO_INTERFAZ};

    SDL_SetRenderDrawColor(render, 35, 58, 34, 255);
    SDL_RenderFillRect(render, &fondo);

    SDL_FRect franja = {0, 0, (float)ancho_tablero, 4};
    SDL_SetRenderDrawColor(render, 130, 166, 83, 255);
    SDL_RenderFillRect(render, &franja);

    SDL_FRect separador = {0, ALTO_INTERFAZ - 3,
                           (float)ancho_tablero, 3};
    SDL_SetRenderDrawColor(render, 25, 42, 25, 255);
    SDL_RenderFillRect(render, &separador);

    dibujar_panel(render, 5, ancho_panel - 10, "SOLES");
    dibujar_panel(render, ancho_panel + 5, ancho_panel - 10, "CASA");
    dibujar_panel(render, ancho_panel * 2 + 5, ancho_panel - 10, "OLEADA");
    dibujar_panel(render, ancho_panel * 3 + 5, ancho_panel - 10, "ESTADO");

    dibujar_sol(render, 27, 43);
    char texto[50];

    snprintf(texto, sizeof(texto), "%d", soles);
    SDL_SetRenderDrawColor(render, 255, 225, 105, 255);
    SDL_RenderDebugText(render, 49, 40, texto);

    snprintf(texto, sizeof(texto), "%d", vida_casa);
    SDL_SetRenderDrawColor(render, 255, 255, 255, 255);
    SDL_RenderDebugText(render, ancho_panel + 18, 40, texto);

    snprintf(texto, sizeof(texto), "%d / %d",
             estado->oleada_actual, config->oleadas_max);
    SDL_RenderDebugText(render, ancho_panel * 2 + 18, 40, texto);

    if (estado->fase == PREPARACION)
        snprintf(texto, sizeof(texto), "Preparacion");
    else if (estado->fase == OLEADA)
        snprintf(texto, sizeof(texto), "En curso");
    else if (estado->fase == DESCANSO)
        snprintf(texto, sizeof(texto), "Descanso");
    else
        snprintf(texto, sizeof(texto), "Terminado");

    SDL_RenderDebugText(render, ancho_panel * 3 + 17, 32, texto);

    if (estado->fase == PREPARACION || estado->fase == DESCANSO) {
        snprintf(texto, sizeof(texto), "%d segundos", estado->tiempo_restante);
        SDL_RenderDebugText(render, ancho_panel * 3 + 17, 44, texto);
    }
}

//dibujar pequeños detalles sobre el cesped
static void dibujar_detalles_cesped(SDL_Renderer *render,
                                    int fila, int columna,
                                    int posicion_x, int posicion_y) {
    int numero = fila * 17 + columna * 31;

    if (numero % 3 != 0) {
        SDL_SetRenderDrawColor(render, 65, 125, 48, 255);
        SDL_RenderLine(render, posicion_x + 18, posicion_y + 102,
                       posicion_x + 15, posicion_y + 95);
        SDL_RenderLine(render, posicion_x + 18, posicion_y + 102,
                       posicion_x + 21, posicion_y + 93);
        SDL_RenderLine(render, posicion_x + 18, posicion_y + 102,
                       posicion_x + 25, posicion_y + 98);
        SDL_SetRenderDrawColor(render, 110, 160, 65, 255);
        SDL_RenderLine(render, posicion_x + 18, posicion_y + 102,
                       posicion_x + 18, posicion_y + 94);
    }

    if (numero % 7 == 0) {
        int flor_x = posicion_x + 92;
        int flor_y = posicion_y + 27;
        SDL_SetRenderDrawColor(render, 235, 220, 175, 255);
        dibujar_circulo(render, flor_x - 4, flor_y, 3);
        dibujar_circulo(render, flor_x + 4, flor_y, 3);
        dibujar_circulo(render, flor_x, flor_y - 4, 3);
        dibujar_circulo(render, flor_x, flor_y + 4, 3);
        SDL_SetRenderDrawColor(render, 245, 190, 65, 255);
        dibujar_circulo(render, flor_x, flor_y, 3);
    }

    if (numero % 4 == 0) {
        SDL_SetRenderDrawColor(render, 75, 135, 53, 255);
        SDL_RenderLine(render, posicion_x + 108, posicion_y + 105,
                       posicion_x + 105, posicion_y + 99);
        SDL_RenderLine(render, posicion_x + 108, posicion_y + 105,
                       posicion_x + 111, posicion_y + 97);
        SDL_RenderLine(render, posicion_x + 108, posicion_y + 105,
                       posicion_x + 114, posicion_y + 102);
    }

    if (numero % 5 == 0) {
        SDL_SetRenderDrawColor(render, 95, 145, 65, 255);
        SDL_RenderLine(render, posicion_x + 52, posicion_y + 24,
                       posicion_x + 56, posicion_y + 22);
        SDL_RenderLine(render, posicion_x + 56, posicion_y + 22,
                       posicion_x + 60, posicion_y + 24);
    }

    //pequeñas piedras decorativas
    if (numero % 11 == 0) {
        SDL_SetRenderDrawColor(render, 125, 130, 95, 255);
        SDL_FRect piedra = {(float)posicion_x + 75,
                            (float)posicion_y + 83, 8, 5};
        SDL_RenderFillRect(render, &piedra);
        SDL_SetRenderDrawColor(render, 175, 175, 135, 255);
        SDL_RenderLine(render, piedra.x + 2, piedra.y + 1,
                       piedra.x + 5, piedra.y + 1);
    }
}

//dar profundidad a los bordes de las casillas
static void dibujar_bordes_cesped(SDL_Renderer *render,
                                  SDL_FRect rectangulo) {
    SDL_SetRenderDrawColor(render, 30, 75, 32, 255);
    SDL_RenderLine(render, rectangulo.x, rectangulo.y + rectangulo.h - 1,
                   rectangulo.x + rectangulo.w, rectangulo.y + rectangulo.h - 1);
    SDL_RenderLine(render, rectangulo.x + rectangulo.w - 1, rectangulo.y,
                   rectangulo.x + rectangulo.w - 1, rectangulo.y + rectangulo.h);

    SDL_SetRenderDrawColor(render, 105, 150, 72, 255);
    SDL_RenderLine(render, rectangulo.x, rectangulo.y,
                   rectangulo.x + rectangulo.w - 1, rectangulo.y);
    SDL_RenderLine(render, rectangulo.x, rectangulo.y,
                   rectangulo.x, rectangulo.y + rectangulo.h - 1);

    SDL_SetRenderDrawColor(render, 125, 165, 83, 255);
    SDL_FRect borde = {rectangulo.x + 2, rectangulo.y + 2,
                       rectangulo.w - 4, rectangulo.h - 4};
    SDL_RenderRect(render, &borde);
}

//decorar los extremos del escenario
static void dibujar_decoracion_tablero(SDL_Renderer *render, Mapa *mapa) {
    int ancho = mapa->columnas * TAM_PIX;
    int alto = mapa->filas * TAM_PIX + ALTO_INTERFAZ;

    SDL_SetRenderDrawColor(render, 78, 55, 34, 255);
    SDL_FRect borde_inferior = {0, (float)(alto - 4), (float)ancho, 4};
    SDL_RenderFillRect(render, &borde_inferior);

    SDL_SetRenderDrawColor(render, 145, 105, 62, 255);
    SDL_RenderLine(render, 0, ALTO_INTERFAZ,
                   0, (float)alto);
    SDL_RenderLine(render, (float)(ancho - 1), ALTO_INTERFAZ,
                   (float)(ancho - 1), (float)alto);

    //marcas de tierra junto al borde inferior
    SDL_SetRenderDrawColor(render, 105, 82, 48, 255);
    for (int columna = 0; columna < mapa->columnas; columna++) {
        int x = columna * TAM_PIX + 18 + (columna % 3) * 17;
        SDL_RenderLine(render, (float)x, (float)(alto - 3),
                       (float)(x + 7), (float)(alto - 3));
    }
}

//dibujar el suelo debajo de una planta o zombie
static void dibujar_suelo_personaje(SDL_Renderer *render,
                                    int posicion_x, int posicion_y,
                                    int es_zombie) {
    if (es_zombie)
        SDL_SetRenderDrawColor(render, 55, 65, 38, 255);
    else
        SDL_SetRenderDrawColor(render, 35, 75, 30, 255);

    dibujar_sombra(render, posicion_x + TAM_PIX / 2,
                   posicion_y + 106, 38, 11);
    SDL_SetRenderDrawColor(render, 90, 135, 52, 255);
    SDL_RenderLine(render, posicion_x + 43, posicion_y + 110,
                   posicion_x + 85, posicion_y + 110);
}

//dibujar una planta o zombie con sombra
static void dibujar_personaje(SDL_Renderer *render, SDL_Texture *imagen,
                              int posicion_x, int posicion_y,
                              int es_zombie, int movimiento) {
    if (imagen == NULL)
        return;

    dibujar_suelo_personaje(render, posicion_x, posicion_y, es_zombie);
    SDL_FRect personaje = {(float)posicion_x + 7,
        (float)posicion_y + 5 - movimiento, TAM_PIX - 14, TAM_PIX - 14};
    SDL_RenderTexture(render, imagen, NULL, &personaje);
}

//dibujar el borde de la casilla seleccionada
static void dibujar_seleccion(SDL_Renderer *render,
                              int posicion_x, int posicion_y) {
    SDL_FRect borde_exterior = {(float)posicion_x + 2,
        (float)posicion_y + 2, TAM_PIX - 4, TAM_PIX - 4};
    SDL_FRect borde_interior = {(float)posicion_x + 5,
        (float)posicion_y + 5, TAM_PIX - 10, TAM_PIX - 10};

    SDL_SetRenderDrawColor(render, 90, 65, 25, 255);
    SDL_RenderRect(render, &borde_exterior);
    SDL_SetRenderDrawColor(render, 255, 220, 105, 255);
    SDL_RenderRect(render, &borde_interior);
}

//seleccionar una planta usando su número
static void seleccionar_planta(Visuals *visuales, int tipo) {
    if (tipo >= 1 && tipo <= 4)
        visuales->planta_prev = tipo;
}

//dibujar la barra inferior de selección de plantas
static void dibujar_panel_plantas(Visuals *visuales, Config *config,
                                  int soles, int ancho_tablero,
                                  int alto_tablero) {
    SDL_Renderer *render = visuales->render;
    int inicio_y = ALTO_INTERFAZ + alto_tablero;
    SDL_FRect fondo = {0, (float)inicio_y, (float)ancho_tablero,
                       ALTO_PANEL_PLANTAS};

    SDL_SetRenderDrawColor(render, 35, 58, 34, 255);
    SDL_RenderFillRect(render, &fondo);
    SDL_SetRenderDrawColor(render, 130, 166, 83, 255);
    SDL_RenderLine(render, 0, (float)inicio_y,
                   (float)ancho_tablero, (float)inicio_y);

    SDL_Texture *imagenes[4] = {
        visuales->prev_girasol, visuales->prev_lanzag,
        visuales->prev_nuez, visuales->prev_pimenton
    };
    int costos[4] = {
        config->costo_girasol, config->costo_lanzaguisantes,
        config->costo_nuez, config->costo_pimenton
    };
    const char *teclas[4] = {"Z", "X", "C", "V"};
    int ancho_slot = ancho_tablero / 4;

    for (int i = 0; i < 4; i++) {
        int x = i * ancho_slot + 5;
        SDL_FRect tarjeta = {(float)x, (float)inicio_y + 7,
                             (float)ancho_slot - 10, 64};
        int seleccionada = visuales->planta_prev == i + 1;
        int disponible = soles >= costos[i];

        SDL_SetRenderDrawColor(render,
            seleccionada ? 115 : 64,
            seleccionada ? 112 : 99,
            seleccionada ? 55 : 48, 255);
        SDL_RenderFillRect(render, &tarjeta);
        SDL_SetRenderDrawColor(render,
            seleccionada ? 255 : 105,
            seleccionada ? 220 : 143,
            seleccionada ? 105 : 70, 255);
        SDL_RenderRect(render, &tarjeta);

        if (imagenes[i] != NULL) {
            SDL_FRect imagen = {(float)x + 8, (float)inicio_y + 11, 48, 52};
            SDL_RenderTexture(render, imagenes[i], NULL, &imagen);
        }

        char texto[40];
        snprintf(texto, sizeof(texto), "%s  %d", teclas[i], costos[i]);
        if (disponible)
            SDL_SetRenderDrawColor(render, 255, 235, 165, 255);
        else
            SDL_SetRenderDrawColor(render, 165, 165, 150, 255);

        SDL_RenderDebugText(render, x + 60, inicio_y + 27, texto);

        if (!disponible) {
            SDL_SetRenderDrawColor(render, 185, 65, 55, 255);
            SDL_RenderDebugText(render, x + 60, inicio_y + 43, "Faltan soles");
        }
        else if (seleccionada) {
            SDL_SetRenderDrawColor(render, 220, 245, 175, 255);
            SDL_RenderDebugText(render, x + 60, inicio_y + 43, "Seleccionada");
        }
    }
}

//dibujar el menú inicial
int menu(Mapa *mapa) {
    (void)mapa;

    SDL_Window *window = NULL;
    SDL_Renderer *render = NULL;
    SDL_Texture *menu1 = NULL;
    SDL_Texture *menu2 = NULL;
    SDL_AudioStream *stream = NULL;
    Uint8 *datos_audio = NULL;
    Uint32 longitud_audio = 0;
    SDL_AudioSpec formato_audio;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("Error al iniciar SDL: %s", SDL_GetError());
        return 1;
    }

    window = SDL_CreateWindow("Plants vs Zombies", 800, 600, 0);
    if (window == NULL) {
        SDL_Log("Error al crear ventana: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    render = SDL_CreateRenderer(window, NULL);
    if (render == NULL) {
        SDL_Log("Error al crear renderer: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    menu1 = cargarImagen(render, "Imágenes/menu1.png");
    menu2 = cargarImagen(render, "Imágenes/menu2.png");

    if (menu1 == NULL || menu2 == NULL) {
        SDL_DestroyTexture(menu1);
        SDL_DestroyTexture(menu2);
        SDL_DestroyRenderer(render);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    if (!SDL_LoadWAV("Sonidos/musica_menu.wav", &formato_audio,
                     &datos_audio, &longitud_audio)) {
        SDL_Log("Error al cargar audio: %s", SDL_GetError());
    }
    else {
        stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &formato_audio, NULL, NULL);
        if (stream != NULL) {
            SDL_PutAudioStreamData(stream, datos_audio, longitud_audio);
            SDL_ResumeAudioStreamDevice(stream);
        }
    }

    int estado = 1;
    while (estado == 1 || estado == 2) {
        SDL_Event evento;
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_EVENT_QUIT)
                estado = 3;
            else if (evento.type == SDL_EVENT_KEY_DOWN && !evento.key.repeat) {
                if (evento.key.scancode == SDL_SCANCODE_ESCAPE)
                    estado = 3;
                else if (evento.key.scancode == SDL_SCANCODE_SPACE) {
                    if (estado == 1)
                        estado = 2;
                    else
                        estado = 0;
                }
            }
        }

        if (estado == 1 || estado == 2) {
            SDL_RenderClear(render);
            SDL_FRect rectangulo_menu = {0, 0, 800, 600};
            if (estado == 1)
                SDL_RenderTexture(render, menu1, NULL, &rectangulo_menu);
            else
                SDL_RenderTexture(render, menu2, NULL, &rectangulo_menu);
            SDL_RenderPresent(render);
        }
        SDL_Delay(16);
    }

    if (stream != NULL)
        SDL_DestroyAudioStream(stream);
    if (datos_audio != NULL)
        SDL_free(datos_audio);
    SDL_DestroyTexture(menu1);
    SDL_DestroyTexture(menu2);
    SDL_DestroyRenderer(render);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return estado == 3;
}

//iniciar la ventana y cargar los recursos
int iniciar_vis(Visuals *visuales, Mapa *mapa) {
    SDL_AudioSpec formato_audio;

    memset(visuales, 0, sizeof(*visuales));

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("Error al iniciar SDL: %s", SDL_GetError());
        return 1;
    }

    visuales->window = SDL_CreateWindow("Plants vs Zombies",
        mapa->columnas * TAM_PIX,
        mapa->filas * TAM_PIX + ALTO_INTERFAZ + ALTO_PANEL_PLANTAS, 0);

    if (visuales->window == NULL) {
        SDL_Log("Error al crear ventana: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    visuales->render = SDL_CreateRenderer(visuales->window, NULL);
    if (visuales->render == NULL) {
        SDL_Log("Error al crear renderer: %s", SDL_GetError());
        SDL_DestroyWindow(visuales->window);
        visuales->window = NULL;
        SDL_Quit();
        return 1;
    }

    visuales->cesped1 = cargarImagen(visuales->render, "Imágenes/cesped1.png");
    visuales->cesped2 = cargarImagen(visuales->render, "Imágenes/cesped2.png");
    visuales->girasol = cargarImagen(visuales->render, "Imágenes/girasol.png");
    visuales->lanzag = cargarImagen(visuales->render, "Imágenes/lanzag.png");
    visuales->nuez = cargarImagen(visuales->render, "Imágenes/nuez.png");
    visuales->pimenton = cargarImagen(visuales->render, "Imágenes/chile.png");
    visuales->zombie = cargarImagen(visuales->render, "Imágenes/zombie.png");
    visuales->zombie_flag = cargarImagen(visuales->render, "Imágenes/zombie_flag.png");
    visuales->jugador = cargarImagen(visuales->render, "Imágenes/jugador.png");
    visuales->prev_girasol = cargarImagen(visuales->render, "Imágenes/p_girasol.png");
    visuales->prev_lanzag = cargarImagen(visuales->render, "Imágenes/p_lanzag.png");
    visuales->prev_nuez = cargarImagen(visuales->render, "Imágenes/p_nuez.png");
    visuales->prev_pimenton = cargarImagen(visuales->render, "Imágenes/p_chile.png");

    if (visuales->cesped1 == NULL || visuales->cesped2 == NULL ||
        visuales->girasol == NULL || visuales->lanzag == NULL ||
        visuales->nuez == NULL || visuales->pimenton == NULL ||
        visuales->zombie == NULL || visuales->zombie_flag == NULL ||
        visuales->jugador == NULL || visuales->prev_girasol == NULL ||
        visuales->prev_lanzag == NULL || visuales->prev_nuez == NULL ||
        visuales->prev_pimenton == NULL) {
        cerrar_vis(visuales);
        return 1;
    }

    visuales->cantidad_celdas = mapa->filas * mapa->columnas;
    visuales->vidas_anterior = calloc((size_t)visuales->cantidad_celdas,
                                      sizeof(int));
    visuales->celdas_anterior = calloc((size_t)visuales->cantidad_celdas,
                                       sizeof(int));
    visuales->tiempo_danio = calloc((size_t)visuales->cantidad_celdas,
                                    sizeof(Uint64));

    if (visuales->vidas_anterior == NULL ||
        visuales->celdas_anterior == NULL ||
        visuales->tiempo_danio == NULL) {
        SDL_Log("No se pudo reservar memoria para los efectos visuales");
        cerrar_vis(visuales);
        return 1;
    }

    for (int fila = 0; fila < mapa->filas; fila++) {
        for (int columna = 0; columna < mapa->columnas; columna++) {
            int indice = fila * mapa->columnas + columna;
            visuales->vidas_anterior[indice] = mapa->vidas[fila][columna];
            visuales->celdas_anterior[indice] = mapa->celdas[fila][columna];
        }
    }

    if (!SDL_LoadWAV("Sonidos/musica_juego.wav", &formato_audio,
                     &visuales->datos_audio, &visuales->longitud_audio)) {
        SDL_Log("Error al cargar audio: %s", SDL_GetError());
    }
    else {
        visuales->stream = SDL_OpenAudioDeviceStream(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &formato_audio, NULL, NULL);
        if (visuales->stream != NULL) {
            SDL_PutAudioStreamData(visuales->stream,
                visuales->datos_audio, visuales->longitud_audio);
            SDL_ResumeAudioStreamDevice(visuales->stream);
        }
    }

    return 0;
}

//revisar los eventos del jugador
int eventos_vis(Visuals *visuales, Mapa *mapa, Config *config,
                EstadoJuego *estado, int *soles, int *vida_casa) {
    SDL_Event evento;

    while (SDL_PollEvent(&evento)) {
        if (evento.type == SDL_EVENT_QUIT)
            return 0;

        if (evento.type == SDL_EVENT_KEY_DOWN && !evento.key.repeat) {
            //guardar la partida con F5
            if (evento.key.scancode == SDL_SCANCODE_F5) {
                if (guardar_partida("partida.dat", mapa, estado,
                                    *soles, *vida_casa))
                    SDL_Log("Partida guardada correctamente.");
                else
                    SDL_Log("No se pudo guardar la partida.");
                continue;
            }

            //cargar la partida con F9
            if (evento.key.scancode == SDL_SCANCODE_F9) {
                if (cargar_partida("partida.dat", mapa, estado,
                                   soles, vida_casa)) {
                    //actualizar los datos utilizados por los efectos visuales
                    for (int fila = 0; fila < mapa->filas; fila++) {
                        for (int columna = 0; columna < mapa->columnas; columna++) {
                            int indice = fila * mapa->columnas + columna;
                            visuales->vidas_anterior[indice] = mapa->vidas[fila][columna];
                            visuales->celdas_anterior[indice] = mapa->celdas[fila][columna];
                            visuales->tiempo_danio[indice] = 0;
                        }
                    }
                    visuales->cantidad_proyectiles_anterior = (int)estado->cantidad_proyectiles;
                    visuales->destello_disparo = 0;
                    visuales->planta_prev = 0;
                    SDL_Log("Partida cargada correctamente.");
                }
                else {
                    SDL_Log("No se pudo cargar la partida.");
                }
                continue;
            }
        }

        if (estado->fase == TERMINADO) {
            if (evento.type == SDL_EVENT_KEY_DOWN && !evento.key.repeat) {
                if (evento.key.scancode == SDL_SCANCODE_ESCAPE ||
                    evento.key.scancode == SDL_SCANCODE_RETURN ||
                    evento.key.scancode == SDL_SCANCODE_SPACE)
                    return 0;
            }
            continue;
        }

        //selección de planta haciendo clic en la barra inferior
        if (evento.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
            evento.button.button == SDL_BUTTON_LEFT) {
            int alto_tablero = mapa->filas * TAM_PIX;
            int inicio_panel = ALTO_INTERFAZ + alto_tablero;
            int ancho_tablero = mapa->columnas * TAM_PIX;

            if (evento.button.y >= inicio_panel &&
                evento.button.y < inicio_panel + ALTO_PANEL_PLANTAS) {
                int ancho_slot = ancho_tablero / 4;
                int indice = (int)evento.button.x / ancho_slot;
                if (indice >= 0 && indice < 4)
                    seleccionar_planta(visuales, indice + 1);
                continue;
            }

            //recoger soles solo dentro del tablero
            if (evento.button.y >= ALTO_INTERFAZ &&
                evento.button.y < ALTO_INTERFAZ + alto_tablero) {
                recoger_soles(estado, soles, evento.button.x,
                              evento.button.y - ALTO_INTERFAZ);
            }
        }

        movimientos(mapa, evento, &visuales->fila, &visuales->columna);

        if (evento.type == SDL_EVENT_KEY_DOWN && !evento.key.repeat) {
            if (evento.key.scancode == SDL_SCANCODE_Z)
                seleccionar_planta(visuales, 1);
            else if (evento.key.scancode == SDL_SCANCODE_X)
                seleccionar_planta(visuales, 2);
            else if (evento.key.scancode == SDL_SCANCODE_C)
                seleccionar_planta(visuales, 3);
            else if (evento.key.scancode == SDL_SCANCODE_V)
                seleccionar_planta(visuales, 4);
            else if (evento.key.scancode == SDL_SCANCODE_RETURN) {
                if (visuales->planta_prev != 0 &&
                    colocar_planta(mapa, config, soles,
                        visuales->planta_prev, visuales->fila,
                        visuales->columna, estado)) {
                    visuales->planta_prev = 0;
                }
            }
        }
    }

    return 1;
}

//detectar cambios de vida y activar el efecto rojo
static void actualizar_efectos_danio(Visuals *visuales, Mapa *mapa,
                                     Uint64 tiempo) {
    for (int fila = 0; fila < mapa->filas; fila++) {
        for (int columna = 0; columna < mapa->columnas; columna++) {
            int indice = fila * mapa->columnas + columna;
            int vida_actual = mapa->vidas[fila][columna];
            int tipo_actual = mapa->celdas[fila][columna];

            if (tipo_actual == visuales->celdas_anterior[indice] &&
                vida_actual < visuales->vidas_anterior[indice] &&
                vida_actual > 0) {
                visuales->tiempo_danio[indice] = tiempo;
            }

            visuales->vidas_anterior[indice] = vida_actual;
            visuales->celdas_anterior[indice] = tipo_actual;
        }
    }
}

//dibujar el efecto de daño de una casilla
static void dibujar_efecto_danio(Visuals *visuales, int indice,
                                 int posicion_x, int posicion_y,
                                 Uint64 tiempo) {
    if (visuales->tiempo_danio[indice] == 0 ||
        tiempo - visuales->tiempo_danio[indice] > 260)
        return;

    SDL_FRect efecto = {(float)posicion_x + 4, (float)posicion_y + 4,
                        TAM_PIX - 8, TAM_PIX - 8};
    SDL_SetRenderDrawColor(visuales->render, 245, 55, 35, 220);
    SDL_RenderRect(visuales->render, &efecto);

    SDL_FRect esquina = {(float)posicion_x + 7, (float)posicion_y + 7, 10, 10};
    SDL_RenderFillRect(visuales->render, &esquina);
}

//destello breve cuando aparece un nuevo proyectil
static void dibujar_efecto_disparo(Visuals *visuales, Mapa *mapa,
                                   Uint64 tiempo) {
    if (visuales->destello_disparo == 0 ||
        tiempo - visuales->destello_disparo > 150)
        return;

    for (int fila = 0; fila < mapa->filas; fila++) {
        for (int columna = 0; columna < mapa->columnas; columna++) {
            if (mapa->celdas[fila][columna] == LANZAGUISANTES) {
                int x = columna * TAM_PIX;
                int y = fila * TAM_PIX + ALTO_INTERFAZ;
                SDL_SetRenderDrawColor(visuales->render, 255, 220, 90, 255);
                SDL_RenderLine(visuales->render, (float)(x + 96),
                    (float)(y + 54), (float)(x + 112), (float)(y + 48));
                SDL_RenderLine(visuales->render, (float)(x + 96),
                    (float)(y + 64), (float)(x + 115), (float)(y + 64));
                SDL_RenderLine(visuales->render, (float)(x + 96),
                    (float)(y + 74), (float)(x + 112), (float)(y + 80));
            }
        }
    }
}

//pantalla de victoria o derrota
static void dibujar_pantalla_final(SDL_Renderer *render, int victoria,
                                   int ancho, int alto) {
    SDL_SetRenderDrawBlendMode(render, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(render, 10, 18, 12, 205);
    SDL_FRect fondo = {0, 0, (float)ancho, (float)alto};
    SDL_RenderFillRect(render, &fondo);

    SDL_FRect tarjeta = {(float)ancho * 0.16f, (float)alto * 0.32f,
                         (float)ancho * 0.68f, (float)alto * 0.34f};
    SDL_SetRenderDrawColor(render, 45, 75, 43, 255);
    SDL_RenderFillRect(render, &tarjeta);
    SDL_SetRenderDrawColor(render, 225, 205, 125, 255);
    SDL_RenderRect(render, &tarjeta);

    if (victoria) {
        SDL_SetRenderDrawColor(render, 255, 225, 105, 255);
        SDL_RenderDebugText(render, (int)(ancho * 0.42f),
                            (int)(alto * 0.42f), "VICTORIA!");
        SDL_SetRenderDrawColor(render, 240, 245, 220, 255);
        SDL_RenderDebugText(render, (int)(ancho * 0.27f),
            (int)(alto * 0.50f), "Has superado todas las oleadas.");
    }
    else {
        SDL_SetRenderDrawColor(render, 255, 115, 95, 255);
        SDL_RenderDebugText(render, (int)(ancho * 0.44f),
                            (int)(alto * 0.42f), "DERROTA");
        SDL_SetRenderDrawColor(render, 240, 245, 220, 255);
        SDL_RenderDebugText(render, (int)(ancho * 0.27f),
            (int)(alto * 0.50f), "Los zombies llegaron a tu casa.");
    }

    SDL_SetRenderDrawColor(render, 220, 225, 205, 255);
    SDL_RenderDebugText(render, (int)(ancho * 0.30f),
        (int)(alto * 0.57f), "Pulsa ENTER o ESPACIO para salir");
    SDL_SetRenderDrawBlendMode(render, SDL_BLENDMODE_NONE);
}

//dibujar el tablero y sus elementos
void dibujar_vis(Visuals *visuales, Mapa *mapa, EstadoJuego *estado,
                 Config *config, int soles, int vida_casa) {
    SDL_RenderClear(visuales->render);
    Uint64 tiempo = SDL_GetTicks();

    actualizar_efectos_danio(visuales, mapa, tiempo);

    //dibujar el cesped y sus elementos
    for (int fila = 0; fila < mapa->filas; fila++) {
        for (int columna = 0; columna < mapa->columnas; columna++) {
            int posicion_x = columna * TAM_PIX;
            int posicion_y = fila * TAM_PIX + ALTO_INTERFAZ;
            int indice = fila * mapa->columnas + columna;

            SDL_FRect rectangulo_cesped = {(float)posicion_x,
                (float)posicion_y, TAM_PIX, TAM_PIX};

            if ((fila + columna) % 2 == 0)
                SDL_RenderTexture(visuales->render, visuales->cesped1,
                    NULL, &rectangulo_cesped);
            else
                SDL_RenderTexture(visuales->render, visuales->cesped2,
                    NULL, &rectangulo_cesped);

            if (mapa->celdas[fila][columna] == PASTO) {
                dibujar_detalles_cesped(visuales->render, fila, columna,
                                         posicion_x, posicion_y);
            }

            dibujar_bordes_cesped(visuales->render, rectangulo_cesped);

            SDL_Texture *personaje = NULL;
            int es_zombie = 0;

            if (mapa->celdas[fila][columna] == GIRASOL)
                personaje = visuales->girasol;
            else if (mapa->celdas[fila][columna] == LANZAGUISANTES)
                personaje = visuales->lanzag;
            else if (mapa->celdas[fila][columna] == NUEZ)
                personaje = visuales->nuez;
            else if (mapa->celdas[fila][columna] == PIMENTON)
                personaje = visuales->pimenton;
            else if (mapa->celdas[fila][columna] == ZOMBIE) {
                personaje = visuales->zombie;
                es_zombie = 1;
            }
            else if (mapa->celdas[fila][columna] == FLAG_ZOMBIE) {
                personaje = visuales->zombie_flag;
                es_zombie = 1;
            }

            if (personaje != NULL) {
                int movimiento;
                if (es_zombie) {
                    movimiento = calcular_movimiento(
                        tiempo, fila * 180 + columna * 120, 1800, 1);
                }
                else {
                    movimiento = calcular_movimiento(
                        tiempo, fila * 230 + columna * 170, 2400, 2);
                }

                dibujar_personaje(visuales->render, personaje,
                    posicion_x, posicion_y, es_zombie, movimiento);
            }

            dibujar_efecto_danio(visuales, indice, posicion_x,
                                 posicion_y, tiempo);
        }
    }

    //dibujar los proyectiles
    if ((int)estado->cantidad_proyectiles >
        visuales->cantidad_proyectiles_anterior) {
        visuales->destello_disparo = tiempo;
    }
    visuales->cantidad_proyectiles_anterior =
        (int)estado->cantidad_proyectiles;

    for (size_t i = 0; i < estado->cantidad_proyectiles; i++) {
        Proyectil *proyectil = &estado->proyectiles[i];
        float centro_columna = proyectil->columna * TAM_PIX +
                               TAM_PIX * 0.12f;
        float centro_fila = proyectil->fila * TAM_PIX +
                            TAM_PIX * 0.50f + ALTO_INTERFAZ;
        dibujar_guisante(visuales->render, centro_columna, centro_fila);
    }

    dibujar_efecto_disparo(visuales, mapa, tiempo);

    //dibujar los soles que caen en el tablero
    for (size_t i = 0; i < estado->cantidad_soles; i++) {
        Sol *sol = &estado->soles_tablero[i];
        int movimiento = calcular_movimiento(tiempo, (int)i * 350, 1600, 3);
        dibujar_sol(visuales->render, sol->posicion_x,
                    sol->posicion_y + ALTO_INTERFAZ - movimiento);
    }

    //dibujar el cursor y la planta seleccionada
    SDL_Texture *cursores[5] = {
        visuales->jugador, visuales->prev_girasol,
        visuales->prev_lanzag, visuales->prev_nuez,
        visuales->prev_pimenton
    };

    int indice_cursor = visuales->planta_prev;
    if (indice_cursor < 0 || indice_cursor > 4)
        indice_cursor = 0;

    int posicion_cursor_x = visuales->columna * TAM_PIX;
    int posicion_cursor_y = visuales->fila * TAM_PIX + ALTO_INTERFAZ;
    SDL_FRect rectangulo_jugador = {(float)posicion_cursor_x,
        (float)posicion_cursor_y, TAM_PIX, TAM_PIX};

    if (cursores[indice_cursor] != NULL) {
        SDL_RenderTexture(visuales->render, cursores[indice_cursor],
                          NULL, &rectangulo_jugador);
    }

    dibujar_seleccion(visuales->render, posicion_cursor_x, posicion_cursor_y);

    //dibujar las interfaces
    dibujar_interfaz(visuales->render, mapa, estado, config, soles, vida_casa);
    dibujar_panel_plantas(visuales, config, soles,
                          mapa->columnas * TAM_PIX, mapa->filas * TAM_PIX);
    dibujar_decoracion_tablero(visuales->render, mapa);

    if (estado->fase == TERMINADO) {
        dibujar_pantalla_final(visuales->render, vida_casa > 0,
            mapa->columnas * TAM_PIX,
            mapa->filas * TAM_PIX + ALTO_INTERFAZ + ALTO_PANEL_PLANTAS);
    }

    SDL_RenderPresent(visuales->render);
}

//liberar los recursos utilizados
void cerrar_vis(Visuals *visuales) {
    if (visuales->stream != NULL) {
        SDL_DestroyAudioStream(visuales->stream);
        visuales->stream = NULL;
    }

    if (visuales->datos_audio != NULL) {
        SDL_free(visuales->datos_audio);
        visuales->datos_audio = NULL;
    }

    free(visuales->vidas_anterior);
    free(visuales->celdas_anterior);
    free(visuales->tiempo_danio);
    visuales->vidas_anterior = NULL;
    visuales->celdas_anterior = NULL;
    visuales->tiempo_danio = NULL;

    if (visuales->cesped1 != NULL) SDL_DestroyTexture(visuales->cesped1);
    if (visuales->cesped2 != NULL) SDL_DestroyTexture(visuales->cesped2);
    if (visuales->girasol != NULL) SDL_DestroyTexture(visuales->girasol);
    if (visuales->lanzag != NULL) SDL_DestroyTexture(visuales->lanzag);
    if (visuales->nuez != NULL) SDL_DestroyTexture(visuales->nuez);
    if (visuales->pimenton != NULL) SDL_DestroyTexture(visuales->pimenton);
    if (visuales->zombie != NULL) SDL_DestroyTexture(visuales->zombie);
    if (visuales->zombie_flag != NULL) SDL_DestroyTexture(visuales->zombie_flag);
    if (visuales->jugador != NULL) SDL_DestroyTexture(visuales->jugador);
    if (visuales->prev_girasol != NULL) SDL_DestroyTexture(visuales->prev_girasol);
    if (visuales->prev_lanzag != NULL) SDL_DestroyTexture(visuales->prev_lanzag);
    if (visuales->prev_nuez != NULL) SDL_DestroyTexture(visuales->prev_nuez);
    if (visuales->prev_pimenton != NULL) SDL_DestroyTexture(visuales->prev_pimenton);

    if (visuales->render != NULL) {
        SDL_DestroyRenderer(visuales->render);
        visuales->render = NULL;
    }

    if (visuales->window != NULL) {
        SDL_DestroyWindow(visuales->window);
        visuales->window = NULL;
    }

    SDL_Quit();
}
