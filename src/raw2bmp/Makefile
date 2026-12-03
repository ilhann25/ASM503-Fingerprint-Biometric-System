
CC = gcc
NBIS = /c/nbis_install

CFLAGS = -Wall -Wextra -O2 -I$(NBIS)/include
LDFLAGS = -L$(NBIS)/lib

LIBS = -Wl,--start-group \
       -lan2k -lioutil -limage -lutil -lfet \
       -ljpegl -ljpegb -lwsq -lcblas -lclapck -lfft -lf2c \
       -Wl,--end-group -lm

TARGET = raw2an2k
SOURCE = raw2an2k.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET) $(LDFLAGS) $(LIBS)

install: $(TARGET)
	cp $(TARGET) ../../bin/

clean:
	rm -f $(TARGET)

.PHONY: all install clean
