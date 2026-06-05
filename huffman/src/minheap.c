/*
 * minheap.c
 * Implementación del Min-Heap (Cola de Prioridad Mínima) y
 * de los nodos del árbol de Huffman.
 *
 * ESTRUCTURA DEL HEAP (arreglo base-0):
 *
 *          [0]
 *         /   \
 *       [1]   [2]
 *      / \   / \
 *    [3][4][5][6]
 *
 *  padre(i)    = (i - 1) / 2
 *  h_izq(i)    = 2*i + 1
 *  h_der(i)    = 2*i + 2
 *
 * PROPIEDAD: datos[padre] <= datos[hijo]
 * => El mínimo siempre está en datos[0].
 */

#include "minheap.h"
#include <stdlib.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/*  Helpers internos                                                    */
/* ------------------------------------------------------------------ */

/* Intercambia dos punteros dentro del arreglo */
static void intercambiar(NodoHuffman **a, NodoHuffman **b) {
    NodoHuffman *tmp = *a;
    *a = *b;
    *b = tmp;
}

/*
 * sift_up (burbujeo hacia arriba)
 * Llamado después de INSERTAR: el nuevo elemento está en la última
 * posición y sube hasta satisfacer la propiedad de heap.
 *
 *  Mientras el nodo tenga padre y sea MENOR que él → intercambiar.
 */
static void sift_up(MinHeap *h, size_t i) {
    while (i > 0) {
        size_t padre = (i - 1) / 2;
        if (h->datos[i]->frecuencia < h->datos[padre]->frecuencia) {
            intercambiar(&h->datos[i], &h->datos[padre]);
            i = padre;
        } else {
            break; /* propiedad satisfecha */
        }
    }
}

/*
 * sift_down (burbujeo hacia abajo)
 * Llamado después de EXTRAER: la raíz fue reemplazada por el último
 * elemento y debe bajar hasta su posición correcta.
 *
 *  Encuentra el hijo con menor frecuencia; si es menor que el padre
 *  actual → intercambiar y continuar.
 */
static void sift_down(MinHeap *h, size_t i) {
    size_t n = h->tamanio;
    while (1) {
        size_t izq   = 2 * i + 1;
        size_t der   = 2 * i + 2;
        size_t menor = i;

        if (izq < n && h->datos[izq]->frecuencia < h->datos[menor]->frecuencia)
            menor = izq;
        if (der < n && h->datos[der]->frecuencia < h->datos[menor]->frecuencia)
            menor = der;

        if (menor != i) {
            intercambiar(&h->datos[i], &h->datos[menor]);
            i = menor;
        } else {
            break; /* propiedad satisfecha */
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Ciclo de vida del heap                                              */
/* ------------------------------------------------------------------ */

MinHeap *heap_crear(size_t capacidad_inicial) {
    MinHeap *h = malloc(sizeof(MinHeap));
    if (!h) { perror("heap_crear: malloc"); exit(EXIT_FAILURE); }

    h->datos     = malloc(capacidad_inicial * sizeof(NodoHuffman *));
    if (!h->datos) { perror("heap_crear: malloc datos"); exit(EXIT_FAILURE); }

    h->tamanio   = 0;
    h->capacidad = capacidad_inicial;
    return h;
}

void heap_destruir(MinHeap *h) {
    if (!h) return;
    free(h->datos);
    free(h);
}

/* ------------------------------------------------------------------ */
/*  Operaciones principales                                             */
/* ------------------------------------------------------------------ */

/*
 * heap_insertar
 *  1. Verificar si se necesita redimensionar (capacidad dinámica).
 *  2. Colocar el nuevo nodo al final del arreglo.
 *  3. Aplicar sift_up para restaurar la propiedad de heap.
 *
 *  Complejidad: O(log n)
 */
void heap_insertar(MinHeap *h, NodoHuffman *nodo) {
    /* Redimensionar si es necesario (duplicar capacidad) */
    if (h->tamanio == h->capacidad) {
        h->capacidad *= 2;
        h->datos = realloc(h->datos, h->capacidad * sizeof(NodoHuffman *));
        if (!h->datos) { perror("heap_insertar: realloc"); exit(EXIT_FAILURE); }
    }

    /* Insertar al final */
    h->datos[h->tamanio] = nodo;
    h->tamanio++;

    /* Restaurar propiedad de heap */
    sift_up(h, h->tamanio - 1);
}

/*
 * heap_extraer_min
 *  1. Guardar la raíz (mínimo).
 *  2. Mover el último elemento a la raíz.
 *  3. Decrementar tamaño.
 *  4. Aplicar sift_down para restaurar la propiedad.
 *  5. Retornar el mínimo guardado.
 *
 *  Complejidad: O(log n)
 */
NodoHuffman *heap_extraer_min(MinHeap *h) {
    if (heap_esta_vacio(h)) return NULL;

    NodoHuffman *minimo = h->datos[0];

    /* El último pasa a ser la raíz */
    h->tamanio--;
    h->datos[0] = h->datos[h->tamanio];

    /* Restaurar propiedad de heap */
    if (h->tamanio > 0)
        sift_down(h, 0);

    return minimo;
}

/* ------------------------------------------------------------------ */
/*  Utilidades                                                          */
/* ------------------------------------------------------------------ */

int heap_esta_vacio(const MinHeap *h) {
    return h->tamanio == 0;
}

size_t heap_tamanio(const MinHeap *h) {
    return h->tamanio;
}

/* ------------------------------------------------------------------ */
/*  Nodos Huffman                                                       */
/* ------------------------------------------------------------------ */

/* Crea un nodo hoja con el carácter y su frecuencia */
NodoHuffman *nodo_crear(unsigned char caracter, unsigned int frecuencia) {
    NodoHuffman *n = malloc(sizeof(NodoHuffman));
    if (!n) { perror("nodo_crear"); exit(EXIT_FAILURE); }
    n->caracter   = caracter;
    n->frecuencia = frecuencia;
    n->izquierda  = NULL;
    n->derecha    = NULL;
    return n;
}

/*
 * Crea un nodo interno cuya frecuencia es la suma de sus hijos.
 * Los nodos internos no representan ningún carácter directamente;
 * son nodos de combinación en el árbol de Huffman.
 */
NodoHuffman *nodo_crear_interno(NodoHuffman *izq, NodoHuffman *der) {
    NodoHuffman *n = malloc(sizeof(NodoHuffman));
    if (!n) { perror("nodo_crear_interno"); exit(EXIT_FAILURE); }
    n->caracter   = 0; /* sin significado en nodos internos */
    n->frecuencia = izq->frecuencia + der->frecuencia;
    n->izquierda  = izq;
    n->derecha    = der;
    return n;
}

/* Libera recursivamente todo el árbol */
void nodo_destruir(NodoHuffman *nodo) {
    if (!nodo) return;
    nodo_destruir(nodo->izquierda);
    nodo_destruir(nodo->derecha);
    free(nodo);
}
