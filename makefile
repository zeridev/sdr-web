# Project Settings
TARGET = public/modem.js
WRAPPER = modem.c
LIQUID_LIB = ./liquid-dsp/libliquid.a
LIQUID_INC = ./liquid-dsp/include

# Compiler & Flags
CC = emcc
CFLAGS = -O1 \
    -s WASM=1 \
	-s STACK_SIZE=5MB \
	-s ALLOW_MEMORY_GROWTH=1 \
    -s EXPORTED_FUNCTIONS='["_init_modem", "_get_samples_for_symbol", "_cleanup", "_malloc", "_free"]' \
    -s EXPORTED_RUNTIME_METHODS='["cwrap", "HEAPF32"]' \
    -s ALLOW_MEMORY_GROWTH=1 \
	-s MODULARIZE=1 \
	-s EXPORT_NAME="createWasm"


all: $(TARGET)

$(TARGET): $(WRAPPER) $(LIQUID_LIB)
	$(CC) $(WRAPPER) $(LIQUID_LIB) -I$(LIQUID_INC) $(CFLAGS) -o $(TARGET)

clean:
	rm -f ./public/modem.js ./public/modem.wasm

.PHONY: all clean