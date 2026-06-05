# ============================================================
#  Makefile — Compresor/Descompresor Huffman
# ============================================================

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -Iinclude
TARGET  = huffman
SRC     = src/main.c src/huffman.c src/minheap.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "  ✓ Compilado: ./$(TARGET)"

clean:
	rm -f $(TARGET) *.bin *.out tests/salida_*.txt tests/prueba.bin

# Test rápido: comprimir y descomprimir un archivo de prueba
test: $(TARGET)
	@echo "--- Creando archivo de prueba ---"
	@echo "Hola Mundo! Esta es una prueba del compresor Huffman." > tests/prueba.txt
	@echo "El algoritmo de Huffman asigna codigos mas cortos a los caracteres mas frecuentes." >> tests/prueba.txt
	@echo "Estructura de Datos - Universidad" >> tests/prueba.txt
	@./$(TARGET) -c tests/prueba.txt tests/prueba.bin
	@./$(TARGET) -d tests/prueba.bin tests/salida_descomprimida.txt
	@echo ""
	@echo "--- Verificando integridad (diff) ---"
	@diff tests/prueba.txt tests/salida_descomprimida.txt && echo "  ✓ Archivos IDENTICOS — compresión sin pérdida OK" || echo "  ✗ ERROR: los archivos difieren"
