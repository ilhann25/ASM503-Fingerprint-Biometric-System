CC = gcc
CFLAGS = -Wall -O2
LIBS = -ltiff

TARGET = tiff2raw
SOURCE = tiff2raw.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET) $(LIBS)

install: $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET)

.PHONY: all install clean