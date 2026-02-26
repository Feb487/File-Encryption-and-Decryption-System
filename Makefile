CC = gcc
CFLAGS = -Wall -Wextra
TARGET = mycrypt
OBJ = main.o crypto.o ui.o

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

main.o: main.c crypto.h ui.h
	$(CC) $(CFLAGS) -c main.c

crypto.o: crypto.c crypto.h
	$(CC) $(CFLAGS) -c crypto.c

ui.o: ui.c ui.h
	$(CC) $(CFLAGS) -c ui.c

clean:
	rm -f *.o $(TARGET)