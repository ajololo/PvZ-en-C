#include "Tarea1.h"
#include "Tarea2.h"
#include "visuals.h"

int main(int argc, char **argv) {
    // Comprobar que se recibieron los dos nombres de archivo
    if (argc != 3) {
        printf("Uso: %s Config.txt Mapa.txt\n", argv[0]);
        return 1;
    }

    // Crear las estructuras donde guardaremos los datos
    Config config;
    Mapa mapa;
    EstadoJuego estado;

    //lee el archivo de configuracion y si no se puede abri correctamente da 1
    if (leer_config(argv[1], &config) != 0) {
    printf("No se pudo cargar la configuracion\n");
    return 1;
    }
    int soles = config.soles_iniciales;
    int vida_casa = config.vida_casa;
    //lee el archivo del mapa y si no se puede abrir correctamente da 1
    if (leer_mapa(argv[2], &mapa) != 0) {
        printf("No se pudo cargar el mapa\n");
        return 1;
    }

    int mostrando_menu = menu(&mapa);
    if(mostrando_menu == 1)
        return EXIT_FAILURE;
    else if(mostrando_menu == 2)
        return EXIT_SUCCESS;

    inicializar_vidas(&mapa, &config);
    inicializar_estado_juego(&estado, &config);
    Visuals v = {0};
    if(iniciar_vis(&v, &mapa) != 0) {
        liberar_mapa(&mapa);
        return EXIT_FAILURE;
    }


    int estado_vis = 1;
    while (estado_vis && estado.fase != TERMINADO) {
        estado_vis = eventos_vis(&v, &mapa, &config, &estado, &soles);
        actualizar_juego(&mapa, &config, &estado, &soles, &vida_casa);
        dibujar_vis(&v, &mapa);
        SDL_Delay(16);
    }

    cerrar_vis(&v); 

    //resultado del juego
    if (vida_casa <= 0) {
        printf("Derrota! los zombies ganaron!\n");
    }
    else {
        printf("Ganaste! terminaron las oleadas\n");
    }

    liberar_mapa(&mapa);
    return 0;
}
