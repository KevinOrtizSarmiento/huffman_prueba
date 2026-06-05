/*
 * huffman.c
 * Implementación del algoritmo de Huffman:
 *   - Construcción del árbol óptimo usando el Min-Heap
 *   - Generación de la tabla de códigos
 *   - Serialización/deserialización del árbol
 *   - Compresión y descompresión de archivos
 *
 * FORMATO DEL ARCHIVO .bin:
 * ┌─────────────────────────────────────────────────────┐
 * │  [4 bytes] Cantidad de bytes del texto original      │
 * │  [n bytes] Árbol de Huffman serializado (preorden)   │
 * │  [m bytes] Datos comprimidos (bits empaquetados)     │
 * └─────────────────────────────────────────────────────┘
 *
 * SERIALIZACIÓN DEL ÁRBOL (preorden):
 *   Hoja:    0x01 + 1 byte del carácter
 *   Interno: 0x00, luego hijo izquierdo, luego hijo derecho
 */

#include "huffman.h"
#include "minheap.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/*  Construcción del árbol de Huffman                                   */
/* ------------------------------------------------------------------ */

/*
 * huffman_construir_arbol
 *
 * Algoritmo:
 *  1. Por cada carácter con frecuencia > 0, crear un nodo hoja
 *     e insertarlo en el Min-Heap.
 *  2. Mientras el heap tenga más de 1 elemento:
 *     a. Extraer los dos nodos con MENOR frecuencia (n1, n2).
 *     b. Crear un nodo interno con frecuencia = n1 + n2.
 *     c. Insertar el nodo interno de vuelta en el heap.
 *  3. El único nodo que queda es la raíz del árbol de Huffman.
 *
 * Los caracteres más frecuentes quedan más cerca de la raíz
 * (códigos más cortos) y los menos frecuentes más lejos
 * (códigos más largos) → compresión óptima.
 */
NodoHuffman *huffman_construir_arbol(unsigned int frecuencias[ALFABETO]) {
    MinHeap *heap = heap_crear(ALFABETO);

    /* Insertar todos los caracteres presentes en el texto */
    for (int i = 0; i < ALFABETO; i++) {
        if (frecuencias[i] > 0) {
            NodoHuffman *hoja = nodo_crear((unsigned char)i, frecuencias[i]);
            heap_insertar(heap, hoja);
        }
    }

    /* Caso especial: archivo con un solo carácter único */
    if (heap_tamanio(heap) == 1) {
        NodoHuffman *unico = heap_extraer_min(heap);
        /* Crear nodo interno ficticio para que el árbol tenga profundidad >= 1 */
        NodoHuffman *raiz = nodo_crear_interno(unico, nodo_crear(unico->caracter, 0));
        heap_destruir(heap);
        return raiz;
    }

    /* Algoritmo de Huffman: combinar los dos mínimos repetidamente */
    while (heap_tamanio(heap) > 1) {
        NodoHuffman *n1 = heap_extraer_min(heap); /* menor frecuencia */
        NodoHuffman *n2 = heap_extraer_min(heap); /* segunda menor    */

        NodoHuffman *interno = nodo_crear_interno(n1, n2);
        heap_insertar(heap, interno);
    }

    NodoHuffman *raiz = heap_extraer_min(heap);
    heap_destruir(heap);
    return raiz;
}

/* ------------------------------------------------------------------ */
/*  Generación de códigos (DFS sobre el árbol)                         */
/* ------------------------------------------------------------------ */

/*
 * generar_codigos_recursivo
 *
 * Recorre el árbol en profundidad (DFS):
 *   - Al ir al hijo IZQUIERDO se agrega '0' al código.
 *   - Al ir al hijo DERECHO  se agrega '1' al código.
 *   - Al llegar a una HOJA, se guarda el código acumulado.
 *
 * El parámetro `codigo_actual` actúa como una pila de caracteres
 * que se va construyendo durante el recorrido.
 */
static void generar_codigos_recursivo(NodoHuffman *nodo,
                                      char *codigo_actual,
                                      int   profundidad,
                                      CodigoHuffman tabla[ALFABETO])
{
    if (!nodo) return;

    /* Hoja: guardar el código acumulado */
    if (!nodo->izquierda && !nodo->derecha) {
        codigo_actual[profundidad] = '\0';
        strcpy(tabla[nodo->caracter].codigo, codigo_actual);
        tabla[nodo->caracter].longitud = profundidad;
        return;
    }

    /* Rama izquierda → bit '0' */
    codigo_actual[profundidad] = '0';
    generar_codigos_recursivo(nodo->izquierda, codigo_actual,
                              profundidad + 1, tabla);

    /* Rama derecha → bit '1' */
    codigo_actual[profundidad] = '1';
    generar_codigos_recursivo(nodo->derecha, codigo_actual,
                              profundidad + 1, tabla);
}

void huffman_generar_codigos(NodoHuffman *raiz, CodigoHuffman tabla[ALFABETO]) {
    char buffer[ALFABETO]; /* máxima profundidad posible = 255 */
    memset(tabla, 0, ALFABETO * sizeof(CodigoHuffman));
    generar_codigos_recursivo(raiz, buffer, 0, tabla);
}

/* ------------------------------------------------------------------ */
/*  Serialización del árbol (preorden)                                  */
/* ------------------------------------------------------------------ */

/*
 * huffman_serializar_arbol
 * Escribe el árbol en preorden en el archivo de salida.
 * Convenio:
 *   0x00 → nodo interno   (continúa con izq y der)
 *   0x01 → hoja           (siguiente byte = carácter)
 */
void huffman_serializar_arbol(NodoHuffman *raiz, FILE *salida) {
    if (!raiz) return;

    if (!raiz->izquierda && !raiz->derecha) {
        /* Hoja */
        unsigned char marca = 0x01;
        fwrite(&marca, 1, 1, salida);
        fwrite(&raiz->caracter, 1, 1, salida);
    } else {
        /* Nodo interno */
        unsigned char marca = 0x00;
        fwrite(&marca, 1, 1, salida);
        huffman_serializar_arbol(raiz->izquierda, salida);
        huffman_serializar_arbol(raiz->derecha,   salida);
    }
}

/*
 * huffman_deserializar_arbol
 * Lee el árbol del archivo siguiendo el mismo convenio de preorden.
 */
NodoHuffman *huffman_deserializar_arbol(FILE *entrada) {
    unsigned char marca;
    if (fread(&marca, 1, 1, entrada) != 1) return NULL;

    if (marca == 0x01) {
        /* Hoja */
        unsigned char caracter;
        if (fread(&caracter, 1, 1, entrada) != 1) return NULL;
        return nodo_crear(caracter, 0);
    } else {
        /* Nodo interno: leer hijo izquierdo y derecho */
        NodoHuffman *izq = huffman_deserializar_arbol(entrada);
        NodoHuffman *der = huffman_deserializar_arbol(entrada);
        return nodo_crear_interno(izq, der);
    }
}

/* ------------------------------------------------------------------ */
/*  Compresión                                                          */
/* ------------------------------------------------------------------ */

/*
 * huffman_comprimir
 *
 * Pasos:
 *  1. Leer el archivo de entrada completo.
 *  2. Contar la frecuencia de cada carácter.
 *  3. Construir el árbol de Huffman.
 *  4. Generar la tabla de códigos.
 *  5. Escribir en el .bin:
 *       a. Tamaño original (4 bytes)
 *       b. Árbol serializado
 *       c. Datos comprimidos (bits empaquetados en bytes)
 *
 * EMPAQUETADO DE BITS:
 *   Se acumula un byte (buffer_bits) rellenando de izquierda
 *   a derecha. Cada vez que se completan 8 bits se vuelca al
 *   archivo. Al final, el byte parcial se rellena con '0' a
 *   la derecha y se escribe igualmente.
 */
int huffman_comprimir(const char *ruta_entrada, const char *ruta_salida) {
    /* --- 1. Leer archivo de entrada --- */
    FILE *entrada = fopen(ruta_entrada, "rb");
    if (!entrada) {
        fprintf(stderr, "Error: no se puede abrir '%s'\n", ruta_entrada);
        return -1;
    }

    fseek(entrada, 0, SEEK_END);
    long tamanio_original = ftell(entrada);
    rewind(entrada);

    if (tamanio_original == 0) {
        fprintf(stderr, "Error: el archivo de entrada está vacío.\n");
        fclose(entrada);
        return -1;
    }

    unsigned char *datos = malloc((size_t)tamanio_original);
    if (!datos) { perror("malloc datos"); fclose(entrada); return -1; }

    fread(datos, 1, (size_t)tamanio_original, entrada);
    fclose(entrada);

    /* --- 2. Contar frecuencias --- */
    unsigned int frecuencias[ALFABETO] = {0};
    for (long i = 0; i < tamanio_original; i++)
        frecuencias[datos[i]]++;

    /* --- 3. Construir árbol y tabla de códigos --- */
    NodoHuffman  *raiz  = huffman_construir_arbol(frecuencias);
    CodigoHuffman tabla[ALFABETO];
    huffman_generar_codigos(raiz, tabla);

    /* --- 5. Escribir archivo comprimido --- */
    FILE *salida = fopen(ruta_salida, "wb");
    if (!salida) {
        fprintf(stderr, "Error: no se puede crear '%s'\n", ruta_salida);
        free(datos); nodo_destruir(raiz);
        return -1;
    }

    /* 5a. Tamaño original en 4 bytes (big-endian) */
    unsigned char tam_bytes[4];
    tam_bytes[0] = (tamanio_original >> 24) & 0xFF;
    tam_bytes[1] = (tamanio_original >> 16) & 0xFF;
    tam_bytes[2] = (tamanio_original >>  8) & 0xFF;
    tam_bytes[3] =  tamanio_original        & 0xFF;
    fwrite(tam_bytes, 1, 4, salida);

    /* 5b. Árbol serializado */
    huffman_serializar_arbol(raiz, salida);

    /* 5c. Datos comprimidos (bits empaquetados) */
    unsigned char buffer_bits = 0;
    int bits_en_buffer = 0;

    for (long i = 0; i < tamanio_original; i++) {
        const char *codigo = tabla[datos[i]].codigo;
        for (int j = 0; codigo[j] != '\0'; j++) {
            /* Desplazar buffer 1 a la izquierda e insertar el nuevo bit */
            buffer_bits = (unsigned char)(buffer_bits << 1);
            if (codigo[j] == '1')
                buffer_bits |= 1;
            bits_en_buffer++;

            /* Cuando el byte está lleno, escribirlo */
            if (bits_en_buffer == 8) {
                fwrite(&buffer_bits, 1, 1, salida);
                buffer_bits   = 0;
                bits_en_buffer = 0;
            }
        }
    }

    /* Byte parcial al final (rellenar con '0' a la derecha) */
    if (bits_en_buffer > 0) {
        buffer_bits = (unsigned char)(buffer_bits << (8 - bits_en_buffer));
        fwrite(&buffer_bits, 1, 1, salida);
    }

    fclose(salida);
    free(datos);
    nodo_destruir(raiz);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Descompresión                                                       */
/* ------------------------------------------------------------------ */

/*
 * huffman_descomprimir
 *
 * Pasos:
 *  1. Leer el tamaño original (4 bytes).
 *  2. Reconstruir el árbol de Huffman deserializándolo.
 *  3. Leer los bytes comprimidos bit a bit:
 *       - '0' → ir al hijo izquierdo
 *       - '1' → ir al hijo derecho
 *       - Al llegar a una hoja → escribir su carácter y
 *         volver a la raíz.
 *     Parar cuando se hayan escrito `tamanio_original` bytes.
 */
int huffman_descomprimir(const char *ruta_entrada, const char *ruta_salida) {
    FILE *entrada = fopen(ruta_entrada, "rb");
    if (!entrada) {
        fprintf(stderr, "Error: no se puede abrir '%s'\n", ruta_entrada);
        return -1;
    }

    /* --- 1. Leer tamaño original --- */
    unsigned char tam_bytes[4];
    if (fread(tam_bytes, 1, 4, entrada) != 4) {
        fprintf(stderr, "Error: archivo .bin inválido (cabecera incompleta).\n");
        fclose(entrada); return -1;
    }
    long tamanio_original = ((long)tam_bytes[0] << 24)
                          | ((long)tam_bytes[1] << 16)
                          | ((long)tam_bytes[2] <<  8)
                          |  (long)tam_bytes[3];

    /* --- 2. Reconstruir árbol --- */
    NodoHuffman *raiz = huffman_deserializar_arbol(entrada);
    if (!raiz) {
        fprintf(stderr, "Error: no se pudo reconstruir el árbol.\n");
        fclose(entrada); return -1;
    }

    /* --- 3. Descomprimir --- */
    FILE *salida = fopen(ruta_salida, "wb");
    if (!salida) {
        fprintf(stderr, "Error: no se puede crear '%s'\n", ruta_salida);
        fclose(entrada); nodo_destruir(raiz); return -1;
    }

    NodoHuffman *actual     = raiz;
    long         escritos   = 0;
    unsigned char byte_leido;

    while (escritos < tamanio_original &&
           fread(&byte_leido, 1, 1, entrada) == 1)
    {
        /* Procesar cada uno de los 8 bits del byte, de mayor a menor */
        for (int bit = 7; bit >= 0 && escritos < tamanio_original; bit--) {
            int b = (byte_leido >> bit) & 1;

            actual = (b == 0) ? actual->izquierda : actual->derecha;

            /* Llegamos a una hoja */
            if (!actual->izquierda && !actual->derecha) {
                fwrite(&actual->caracter, 1, 1, salida);
                escritos++;
                actual = raiz; /* reiniciar desde la raíz */
            }
        }
    }

    fclose(entrada);
    fclose(salida);
    nodo_destruir(raiz);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Diagnóstico / Visualización                                         */
/* ------------------------------------------------------------------ */

/*
 * huffman_imprimir_arbol
 * Muestra el árbol de forma visual rotado 90° en la consola.
 * El hijo derecho se muestra arriba, el izquierdo abajo.
 */
void huffman_imprimir_arbol(NodoHuffman *raiz, int nivel) {
    if (!raiz) return;

    /* Primero el subárbol derecho (aparece arriba en consola) */
    huffman_imprimir_arbol(raiz->derecha, nivel + 1);

    /* Indentación proporcional a la profundidad */
    for (int i = 0; i < nivel * 4; i++) putchar(' ');

    if (!raiz->izquierda && !raiz->derecha) {
        /* Hoja: mostrar carácter y frecuencia */
        if (raiz->caracter == '\n')
            printf("[\\n : %u]\n", raiz->frecuencia);
        else if (raiz->caracter == ' ')
            printf("[' ': %u]\n", raiz->frecuencia);
        else
            printf("[%c  : %u]\n", raiz->caracter, raiz->frecuencia);
    } else {
        /* Nodo interno: mostrar solo la frecuencia */
        printf("(%u)\n", raiz->frecuencia);
    }

    /* Luego el subárbol izquierdo (aparece abajo en consola) */
    huffman_imprimir_arbol(raiz->izquierda, nivel + 1);
}

/* Muestra la tabla de códigos Huffman para los caracteres presentes */
void huffman_imprimir_codigos(CodigoHuffman tabla[ALFABETO],
                              unsigned int frecuencias[ALFABETO])
{
    printf("\n  %-6s  %-8s  %-8s  %s\n",
           "Char", "ASCII", "Frec", "Codigo Huffman");
    printf("  %-6s  %-8s  %-8s  %s\n",
           "------", "--------", "--------", "---------------");

    for (int i = 0; i < ALFABETO; i++) {
        if (frecuencias[i] == 0) continue;
        if (i == '\n')
            printf("  %-6s  %-8d  %-8u  %s\n",
                   "\\n", i, frecuencias[i], tabla[i].codigo);
        else if (i == ' ')
            printf("  %-6s  %-8d  %-8u  %s\n",
                   "SPACE", i, frecuencias[i], tabla[i].codigo);
        else
            printf("  %-6c  %-8d  %-8u  %s\n",
                   (char)i, i, frecuencias[i], tabla[i].codigo);
    }
}
