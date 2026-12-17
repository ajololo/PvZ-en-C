#include "Tarea1.h"
#include "Tarea2.h"
#include "visuals.h"
#include <SDL3/SDL_main.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char **argv) {
    //comprobar que se recibieron los dos nombres de archivo
    if (argc != 3) {
        printf("Uso: %s Config.txt Mapa.txt\n", argv[0]);
        return 1;
    }

    //inicializar los números aleatorios
    srand((unsigned int)time(NULL));

    //crear las estructuras donde guardaremos los datos
    Config config;
    Mapa mapa;
    EstadoJuego estado;

    //leer el archivo de configuracion
    if (leer_config(argv[1], &config) != 0) {
        printf("No se pudo cargar la configuracion\n");
        return 1;
    }

    int soles = config.soles_iniciales;
    int vida_casa = config.vida_casa;

    //leer el archivo del mapa
    if (leer_mapa(argv[2], &mapa) != 0) {
        printf("No se pudo cargar el mapa\n");
        return 1;
    }

    //mostrar el menu
    int mostrando_menu = menu(&mapa);
    if (mostrando_menu == 1) {
        liberar_mapa(&mapa);
        return EXIT_SUCCESS;
    }

    //inicializar el juego
    inicializar_vidas(&mapa, &config);
    inicializar_estado_juego(&estado, &config);

    //iniciar la parte visual
    Visuals visuales = {0};
    if (iniciar_vis(&visuales, &mapa) != 0) {
        liberar_proyectiles(&estado);
        liberar_soles(&estado);
        cerrar_vis(&visuales);
        liberar_mapa(&mapa);
        return EXIT_FAILURE;
    }

    //bucle principal del juego
    int estado_vis = 1;
    while (estado_vis) {
        estado_vis = eventos_vis(&visuales, &mapa, &config,
                                 &estado, &soles, &vida_casa);
        if (!estado_vis)
            break;

        //la lógica deja de avanzar cuando aparece la pantalla final
        if (estado.fase != TERMINADO) {
            //volver a cargar la musica cuando termine de reproducirse
            if (visuales.stream != NULL && visuales.datos_audio != NULL &&
                SDL_GetAudioStreamQueued(visuales.stream) <= 0) {
                SDL_PutAudioStreamData(visuales.stream,
                    visuales.datos_audio, visuales.longitud_audio);
            }
            actualizar_juego(&mapa, &config, &estado, &soles, &vida_casa);
        }

        dibujar_vis(&visuales, &mapa, &estado, &config, soles, vida_casa);
        SDL_Delay(16);
    }

    //cerrar y liberar los recursos
    cerrar_vis(&visuales);
    liberar_proyectiles(&estado);
    liberar_soles(&estado);
    liberar_mapa(&mapa);

    //mostrar el resultado del juego
    if (vida_casa <= 0)
        printf("Derrota! los zombies ganaron!\n");
    else if (estado.fase == TERMINADO)
        printf("Ganaste! terminaron las oleadas\n");
    else
        printf("Juego cerrado antes de terminar las oleadas\n");

    return 0;
}
