/*
 * main.c
 * Interfaz de consola para el compresor/descompresor Huffman.
 *
 * USO:
 *   ./huffman                        → menú interactivo
 *   ./huffman -c entrada.txt         → comprimir (genera entrada.bin)
 *   ./huffman -c entrada.txt salida.bin
 *   ./huffman -d entrada.bin         → descomprimir (genera entrada.txt)
 *   ./huffman -d entrada.bin salida.txt
 *   ./huffman -i entrada.txt         → mostrar info/estadísticas
 *   ./huffman -h                     → ayuda
 */

#include "huffman.h"
#include "minheap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Colores ANSI (se deshabilitan si la terminal no los soporta)       */
/* ------------------------------------------------------------------ */
#define C_RESET  "\033[0m"
#define C_BOLD   "\033[1m"
#define C_CYAN   "\033[36m"
#define C_GREEN  "\033[32m"
#define C_YELLOW "\033[33m"
#define C_RED    "\033[31m"
#define C_BLUE   "\033[34m"
#define C_MAGENTA "\033[35m"

/* ------------------------------------------------------------------ */
/*  Banner                                                              */
/* ------------------------------------------------------------------ */
static void imprimir_banner(void) {
    printf("\n");
    printf(C_CYAN C_BOLD);
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║         COMPRESOR HUFFMAN  —  Estructura de Datos ║\n");
    printf("  ║         Min-Heap + Árbol Binario de Huffman       ║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n");
    printf(C_RESET "\n");
}

/* ------------------------------------------------------------------ */
/*  Ayuda                                                               */
/* ------------------------------------------------------------------ */
static void imprimir_ayuda(void) {
    printf(C_BOLD "  USO:\n" C_RESET);
    printf("    ./huffman                          Menú interactivo\n");
    printf("    ./huffman -c <entrada.txt>          Comprimir archivo\n");
    printf("    ./huffman -c <entrada.txt> <sal.bin> Comprimir con nombre de salida\n");
    printf("    ./huffman -d <entrada.bin>          Descomprimir archivo\n");
    printf("    ./huffman -d <entrada.bin> <sal.txt> Descomprimir con nombre de salida\n");
    printf("    ./huffman -i <archivo.txt>          Mostrar estadísticas y árbol\n");
    printf("    ./huffman -h                        Esta ayuda\n\n");
}

/* ------------------------------------------------------------------ */
/*  Cambiar extensión de un nombre de archivo                          */
/* ------------------------------------------------------------------ */
static void cambiar_extension(const char *origen, const char *nueva_ext,
                               char *destino, size_t max) {
    strncpy(destino, origen, max - 1);
    destino[max - 1] = '\0';

    char *punto = strrchr(destino, '.');
    if (punto) *punto = '\0'; /* eliminar extensión actual */

    strncat(destino, nueva_ext, max - strlen(destino) - 1);
}

/* ------------------------------------------------------------------ */
/*  Tamaño de archivo                                                   */
/* ------------------------------------------------------------------ */
static long tamanio_archivo(const char *ruta) {
    FILE *f = fopen(ruta, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz;
}

/* ------------------------------------------------------------------ */
/*  Mostrar estadísticas de compresión                                  */
/* ------------------------------------------------------------------ */
static void mostrar_estadisticas(const char *ruta_original,
                                  const char *ruta_comprimido) {
    long orig = tamanio_archivo(ruta_original);
    long comp = tamanio_archivo(ruta_comprimido);

    if (orig <= 0 || comp <= 0) return;

    double ratio = 100.0 * (1.0 - (double)comp / (double)orig);

    printf("\n" C_BOLD "  ── Estadísticas ──────────────────────────────\n" C_RESET);
    printf("  Tamaño original    : %ld bytes\n", orig);
    printf("  Tamaño comprimido  : %ld bytes\n", comp);
    printf("  Ahorro             : " C_GREEN "%.1f%%\n" C_RESET, ratio);
    printf(C_BOLD "  ────────────────────────────────────────────\n\n" C_RESET);
}

/* ------------------------------------------------------------------ */
/*  Mostrar información del árbol y tabla de códigos                   */
/* ------------------------------------------------------------------ */
static void modo_info(const char *ruta) {
    /* Leer archivo */
    FILE *f = fopen(ruta, "rb");
    if (!f) {
        fprintf(stderr, C_RED "  Error: no se puede abrir '%s'\n" C_RESET, ruta);
        return;
    }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    rewind(f);

    if (tam == 0) {
        printf(C_RED "  Archivo vacío.\n" C_RESET);
        fclose(f);
        return;
    }

    unsigned char *datos = malloc((size_t)tam);
    fread(datos, 1, (size_t)tam, f);
    fclose(f);

    /* Frecuencias */
    unsigned int frecuencias[ALFABETO] = {0};
    for (long i = 0; i < tam; i++) frecuencias[datos[i]]++;
    free(datos);

    /* Árbol y códigos */
    NodoHuffman  *raiz = huffman_construir_arbol(frecuencias);
    CodigoHuffman tabla[ALFABETO];
    huffman_generar_codigos(raiz, tabla);

    /* Mostrar tabla de códigos */
    printf(C_BOLD "\n  ── Tabla de códigos Huffman ─────────────────\n" C_RESET);
    huffman_imprimir_codigos(tabla, frecuencias);

    /* Calcular bits totales */
    long bits_huffman = 0;
    for (int i = 0; i < ALFABETO; i++)
        bits_huffman += (long)frecuencias[i] * tabla[i].longitud;

    long bits_sin_comprimir = tam * 8;
    double ratio = 100.0 * (1.0 - (double)bits_huffman / (double)bits_sin_comprimir);

    printf(C_BOLD "\n  ── Eficiencia teórica ───────────────────────\n" C_RESET);
    printf("  Bits sin comprimir : %ld\n", bits_sin_comprimir);
    printf("  Bits con Huffman   : %ld\n", bits_huffman);
    printf("  Reducción teórica  : " C_GREEN "%.1f%%\n\n" C_RESET, ratio);

    /* Mostrar árbol */
    printf(C_BOLD "  ── Árbol de Huffman (rotado 90°) ─────────────\n" C_RESET);
    printf("  (el hijo derecho aparece arriba, izquierdo abajo)\n\n");
    huffman_imprimir_arbol(raiz, 1);

    nodo_destruir(raiz);
}

/* ------------------------------------------------------------------ */
/*  Menú interactivo                                                    */
/* ------------------------------------------------------------------ */
static void menu_interactivo(void) {
    char opcion[8];
    char ruta_entrada[512];
    char ruta_salida[512];

    while (1) {
        printf(C_BOLD C_CYAN "\n  ╔══════════════════════════╗\n");
        printf("  ║         MENÚ PRINCIPAL     ║\n");
        printf("  ╠══════════════════════════╣\n");
        printf("  ║  1. Comprimir   .txt → .bin║\n");
        printf("  ║  2. Descomprimir .bin → .txt║\n");
        printf("  ║  3. Info / Estadísticas     ║\n");
        printf("  ║  4. Salir                   ║\n");
        printf("  ╚══════════════════════════╝\n" C_RESET);
        printf("  Opción: ");

        if (!fgets(opcion, sizeof(opcion), stdin)) break;
        opcion[strcspn(opcion, "\n")] = '\0';

        if (strcmp(opcion, "4") == 0 || strcmp(opcion, "q") == 0) {
            printf(C_GREEN "\n  ¡Hasta luego!\n\n" C_RESET);
            break;
        }

        if (strcmp(opcion, "1") == 0) {
            printf("  Archivo de entrada (.txt): ");
            if (!fgets(ruta_entrada, sizeof(ruta_entrada), stdin)) continue;
            ruta_entrada[strcspn(ruta_entrada, "\n")] = '\0';

            cambiar_extension(ruta_entrada, ".bin", ruta_salida, sizeof(ruta_salida));
            printf("  Archivo de salida  [%s]: ", ruta_salida);

            char tmp[512];
            if (!fgets(tmp, sizeof(tmp), stdin)) continue;
            tmp[strcspn(tmp, "\n")] = '\0';
            if (strlen(tmp) > 0) strncpy(ruta_salida, tmp, sizeof(ruta_salida) - 1);

            printf(C_YELLOW "\n  Comprimiendo '%s'...\n" C_RESET, ruta_entrada);
            if (huffman_comprimir(ruta_entrada, ruta_salida) == 0) {
                printf(C_GREEN "  ✓ Comprimido exitosamente → '%s'\n" C_RESET, ruta_salida);
                mostrar_estadisticas(ruta_entrada, ruta_salida);
            } else {
                printf(C_RED "  ✗ Error durante la compresión.\n" C_RESET);
            }

        } else if (strcmp(opcion, "2") == 0) {
            printf("  Archivo de entrada (.bin): ");
            if (!fgets(ruta_entrada, sizeof(ruta_entrada), stdin)) continue;
            ruta_entrada[strcspn(ruta_entrada, "\n")] = '\0';

            cambiar_extension(ruta_entrada, ".txt", ruta_salida, sizeof(ruta_salida));
            printf("  Archivo de salida  [%s]: ", ruta_salida);

            char tmp[512];
            if (!fgets(tmp, sizeof(tmp), stdin)) continue;
            tmp[strcspn(tmp, "\n")] = '\0';
            if (strlen(tmp) > 0) strncpy(ruta_salida, tmp, sizeof(ruta_salida) - 1);

            printf(C_YELLOW "\n  Descomprimiendo '%s'...\n" C_RESET, ruta_entrada);
            if (huffman_descomprimir(ruta_entrada, ruta_salida) == 0) {
                printf(C_GREEN "  ✓ Descomprimido exitosamente → '%s'\n" C_RESET, ruta_salida);
            } else {
                printf(C_RED "  ✗ Error durante la descompresión.\n" C_RESET);
            }

        } else if (strcmp(opcion, "3") == 0) {
            printf("  Archivo de texto a analizar: ");
            if (!fgets(ruta_entrada, sizeof(ruta_entrada), stdin)) continue;
            ruta_entrada[strcspn(ruta_entrada, "\n")] = '\0';
            modo_info(ruta_entrada);

        } else {
            printf(C_RED "  Opción no válida.\n" C_RESET);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  main                                                                */
/* ------------------------------------------------------------------ */
int main(int argc, char *argv[]) {
    imprimir_banner();

    /* Sin argumentos → menú interactivo */
    if (argc == 1) {
        menu_interactivo();
        return 0;
    }

    /* Con argumentos → modo directo */
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        imprimir_ayuda();
        return 0;
    }

    if (strcmp(argv[1], "-c") == 0) {
        if (argc < 3) {
            fprintf(stderr, C_RED "  Error: falta el archivo de entrada.\n" C_RESET);
            imprimir_ayuda();
            return 1;
        }
        char salida[512];
        if (argc >= 4) {
            strncpy(salida, argv[3], sizeof(salida) - 1);
        } else {
            cambiar_extension(argv[2], ".bin", salida, sizeof(salida));
        }
        printf(C_YELLOW "  Comprimiendo '%s' → '%s'...\n" C_RESET, argv[2], salida);
        if (huffman_comprimir(argv[2], salida) == 0) {
            printf(C_GREEN "  ✓ Éxito.\n" C_RESET);
            mostrar_estadisticas(argv[2], salida);
            return 0;
        }
        return 1;
    }

    if (strcmp(argv[1], "-d") == 0) {
        if (argc < 3) {
            fprintf(stderr, C_RED "  Error: falta el archivo de entrada.\n" C_RESET);
            imprimir_ayuda();
            return 1;
        }
        char salida[512];
        if (argc >= 4) {
            strncpy(salida, argv[3], sizeof(salida) - 1);
        } else {
            cambiar_extension(argv[2], ".txt", salida, sizeof(salida));
        }
        printf(C_YELLOW "  Descomprimiendo '%s' → '%s'...\n" C_RESET, argv[2], salida);
        if (huffman_descomprimir(argv[2], salida) == 0) {
            printf(C_GREEN "  ✓ Éxito.\n" C_RESET);
            return 0;
        }
        return 1;
    }

    if (strcmp(argv[1], "-i") == 0) {
        if (argc < 3) {
            fprintf(stderr, C_RED "  Error: falta el archivo.\n" C_RESET);
            return 1;
        }
        modo_info(argv[2]);
        return 0;
    }

    fprintf(stderr, C_RED "  Argumento desconocido: %s\n" C_RESET, argv[1]);
    imprimir_ayuda();
    return 1;
}
