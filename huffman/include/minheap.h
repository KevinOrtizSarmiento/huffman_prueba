#ifndef MINHEAP_H
#define MINHEAP_H

#include <stddef.h>

/*
 * ============================================================
 *  Nodo del árbol de Huffman
 *  Cada nodo almacena:
 *    - caracter     : el byte que representa (solo hojas)
 *    - frecuencia   : cuántas veces aparece en el archivo
 *    - izquierda / derecha : hijos en el árbol binario
 * ============================================================
 */
typedef struct NodoHuffman {
    unsigned char caracter;
    unsigned int  frecuencia;
    struct NodoHuffman *izquierda;
    struct NodoHuffman *derecha;
} NodoHuffman;

/*
 * ============================================================
 *  Min-Heap (Cola de Prioridad Mínima)
 *  Implementada con un arreglo dinámico.
 *  La propiedad de heap garantiza que el nodo con MENOR
 *  frecuencia siempre esté en la raíz (índice 0).
 *
 *  Índices del arreglo (base 0):
 *    padre(i)      = (i - 1) / 2
 *    hijo_izq(i)   = 2*i + 1
 *    hijo_der(i)   = 2*i + 2
 * ============================================================
 */
typedef struct {
    NodoHuffman **datos;   /* arreglo de punteros a nodos    */
    size_t        tamanio; /* cantidad actual de elementos   */
    size_t        capacidad; /* capacidad máxima del arreglo */
} MinHeap;

/* ---------- Ciclo de vida ---------- */
MinHeap     *heap_crear(size_t capacidad_inicial);
void         heap_destruir(MinHeap *h);

/* ---------- Operaciones principales ---------- */
void         heap_insertar(MinHeap *h, NodoHuffman *nodo);
NodoHuffman *heap_extraer_min(MinHeap *h);

/* ---------- Utilidades ---------- */
int          heap_esta_vacio(const MinHeap *h);
size_t       heap_tamanio(const MinHeap *h);

/* ---------- Nodos Huffman ---------- */
NodoHuffman *nodo_crear(unsigned char caracter, unsigned int frecuencia);
NodoHuffman *nodo_crear_interno(NodoHuffman *izq, NodoHuffman *der);
void         nodo_destruir(NodoHuffman *nodo); /* recursivo */

#endif /* MINHEAP_H */
