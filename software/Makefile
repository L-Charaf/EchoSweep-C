CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I"C:\raylib\include"
LDFLAGS = -L"C:\raylib\lib" -lraylib -lopengl32 -lgdi32 -lwinmm

TARGET = radar
SRC = src/main.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LDFLAGS)

clean:
	del $(TARGET).exe