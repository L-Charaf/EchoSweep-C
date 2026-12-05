# EchoSweep-C Radar System - Cross-Platform Makefile
# Builds the C99 + Raylib desktop GUI without any <windows.h> dependencies.

CC      := gcc
CFLAGS  := -Wall -Wextra -std=c99 -O2
SRC     := src/main.c

ifeq ($(OS),Windows_NT)
    TARGET  := echosweep.exe
    LDFLAGS := -lraylib -lopengl32 -lgdi32 -lwinmm
else
    TARGET  := echosweep
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S),Darwin)
        LDFLAGS := -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    else
        LDFLAGS := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    endif
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) echosweep echosweep.exe
