# Compresor / Descompresor Huffman
### Estructura de Datos — Implementación en C

---

## ¿Qué hace este programa?

Comprime archivos `.txt` a `.bin` y los descomprime de vuelta a `.txt` **sin pérdida de información**, usando el **algoritmo de codificación de Huffman**.

---

## Estructura del proyecto

```
huffman/
├── include/
│   ├── minheap.h       — Interfaz del Min-Heap (Cola de Prioridad)
│   └── huffman.h       — Interfaz del algoritmo de Huffman
├── src/
│   ├── minheap.c       — Implementación del Min-Heap y nodos del árbol
│   ├── huffman.c       — Algoritmo Huffman: árbol, codigos, I/O
│   └── main.c          — Interfaz de consola (menú + flags)
├── tests/              — Archivos de prueba (generados con `make test`)
├── Makefile
└── README.md
```

---

## Compilar y ejecutar

```bash
make              # compilar
make test         # compilar + prueba automática de integridad
./huffman         # menú interactivo
```

---

## Uso desde consola (flags)

| Comando | Descripción |
|---|---|
| `./huffman` | Abre el menú interactivo |
| `./huffman -c archivo.txt` | Comprimir → genera `archivo.bin` |
| `./huffman -c arch.txt sal.bin` | Comprimir con nombre de salida personalizado |
| `./huffman -d archivo.bin` | Descomprimir → genera `archivo.txt` |
| `./huffman -d arch.bin sal.txt` | Descomprimir con nombre de salida personalizado |
| `./huffman -i archivo.txt` | Mostrar árbol, tabla de códigos y eficiencia |
| `./huffman -h` | Ayuda |

---

## Conceptos implementados

### 1. Min-Heap (Cola de Prioridad Mínima)

Implementado con un **arreglo dinámico** (sin librerías externas).

```
Índices del arreglo (base 0):
  padre(i)   = (i - 1) / 2
  h_izq(i)   = 2*i + 1
  h_der(i)   = 2*i + 2

Propiedad: frecuencia[padre] ≤ frecuencia[hijo]
           → el mínimo siempre está en datos[0]
```

**Operaciones:**
- `heap_insertar` — O(log n): inserta al final y hace **sift_up** (burbujeo hacia arriba)
- `heap_extraer_min` — O(log n): extrae la raíz, mueve el último a la raíz y hace **sift_down** (burbujeo hacia abajo)
- Redimensionamiento dinámico (duplica capacidad cuando se llena)

### 2. Árbol de Huffman

**Construcción (algoritmo greedy):**

```
1. Por cada carácter con frecuencia > 0:
     → crear nodo hoja e insertarlo en el Min-Heap

2. Mientras el heap tenga más de 1 elemento:
     n1 = heap_extraer_min()   ← menor frecuencia
     n2 = heap_extraer_min()   ← segunda menor
     interno = nodo(n1, n2)    ← frecuencia = n1 + n2
     heap_insertar(interno)

3. La raíz que queda es el árbol de Huffman óptimo.
```

**Por qué es óptimo:** Los caracteres más frecuentes quedan más cerca de la raíz (códigos más cortos), y los menos frecuentes más lejos (códigos más largos).

### 3. Generación de códigos (DFS)

Se recorre el árbol en profundidad (DFS):
- Ir al hijo **izquierdo** → agregar `'0'` al código actual
- Ir al hijo **derecho**  → agregar `'1'` al código actual
- Al llegar a una **hoja** → guardar el código acumulado para ese carácter

### 4. Formato del archivo `.bin`

```
┌─────────────────────────────────────────────────────┐
│  [4 bytes] Tamaño original del texto (big-endian)    │
│  [n bytes] Árbol de Huffman serializado (preorden)   │
│  [m bytes] Datos comprimidos (bits empaquetados)     │
└─────────────────────────────────────────────────────┘
```

**Serialización del árbol (preorden):**
- Nodo interno: byte `0x00`, luego hijo izquierdo, luego hijo derecho
- Hoja:         byte `0x01` + 1 byte del carácter

**Empaquetado de bits:**
Los códigos binarios se empacan de izquierda a derecha en bytes completos. El último byte parcial se rellena con `0` a la derecha.

### 5. Descompresión

Se lee el árbol serializado y se navega bit a bit:
- `0` → ir al hijo izquierdo
- `1` → ir al hijo derecho
- Al llegar a una hoja → escribir su carácter y volver a la raíz

Se escribe exactamente `tamanio_original` bytes (guardado en la cabecera), garantizando que los bits de relleno del último byte sean ignorados.

---

## Ejemplo de ejecución con `-i`

```
  ── Tabla de códigos Huffman ─────────────────
  Char    ASCII     Frec      Codigo Huffman
  ------  --------  --------  ---------------
  SPACE   32        10        101
  a       97        8         000
  e       101       7         001
  o       111       6         011
  ...

  ── Eficiencia teórica ───────────────────────
  Bits sin comprimir : 1368
  Bits con Huffman   : 712
  Reducción teórica  : 47.9%

  ── Árbol de Huffman (rotado 90°) ─────────────
  (el hijo derecho aparece arriba, izquierdo abajo)
      [o  : 6]
  (13)
      [e  : 7]
(30)
      [a  : 8]
  (20)
      [' ': 10]
```

---

## Garantía de sin pérdida

El programa almacena el tamaño exacto del archivo original en la cabecera del `.bin`. Durante la descompresión, se escriben exactamente ese número de bytes, ignorando cualquier bit de relleno. Esto garantiza que:

```
original.txt  →  comprimir  →  archivo.bin
archivo.bin   →  descomprimir  →  copia_exacta.txt

diff original.txt copia_exacta.txt  →  (sin diferencias)
```

---

## Complejidades

| Operación | Complejidad |
|---|---|
| Contar frecuencias | O(n) |
| Construir Min-Heap | O(k log k), k = caracteres únicos ≤ 256 |
| Generar árbol Huffman | O(k log k) |
| Generar tabla de códigos (DFS) | O(k) |
| Comprimir | O(n · L_avg), L_avg = longitud promedio del código |
| Descomprimir | O(n · L_avg) |

---

## Autores

Proyecto académico — Estructura de Datos
