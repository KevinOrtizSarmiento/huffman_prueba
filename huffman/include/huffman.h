#ifndef HUFFMAN_H
#define HUFFMAN_H

#include "minheap.h"
#include <stdio.h>

/* Tamaño del alfabeto (todos los bytes posibles: 0-255) */
#define ALFABETO 256

/*
 * ============================================================
 *  Tabla de códigos Huffman
 *  Para cada carácter se guarda su código binario como cadena
 *  de '0' y '1', y su longitud en bits.
 *
 *  Ejemplo: 'A' -> codigo = "101", longitud = 3
 * ============================================================
 */
typedef struct {
    char  codigo[ALFABETO]; /* representación binaria  */
    int   longitud;         /* cantidad de bits usados */
} CodigoHuffman;

/* ---------- Construcción del árbol ---------- */
NodoHuffman *huffman_construir_arbol(unsigned int frecuencias[ALFABETO]);

/* ---------- Generación de códigos ---------- */
void huffman_generar_codigos(NodoHuffman *raiz, CodigoHuffman tabla[ALFABETO]);

/* ---------- Serialización del árbol (para el archivo .bin) ---------- */
/*
 * El árbol se serializa en preorden:
 *   - Hoja:   escribir byte 0x01 + el carácter
 *   - Interno: escribir byte 0x00, luego hijo izq y der recursivamente
 */
void         huffman_serializar_arbol(NodoHuffman *raiz, FILE *salida);
NodoHuffman *huffman_deserializar_arbol(FILE *entrada);

/* ---------- Compresión / Descompresión ---------- */
int huffman_comprimir(const char *ruta_entrada, const char *ruta_salida);
int huffman_descomprimir(const char *ruta_entrada, const char *ruta_salida);

/* ---------- Diagnóstico ---------- */
void huffman_imprimir_arbol(NodoHuffman *raiz, int nivel);
void huffman_imprimir_codigos(CodigoHuffman tabla[ALFABETO],
                              unsigned int frecuencias[ALFABETO]);

#endif /* HUFFMAN_H */
