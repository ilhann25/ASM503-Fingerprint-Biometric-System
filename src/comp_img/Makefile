
CC = gcc
CFLAGS = -Wall -Wextra -O2

TARGET = comp_img
SOURCE = comp_img.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

install: $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET)

.PHONY: all install clean
