CC = gcc
CFLAGS = -O2 -Wall -fopenmp
LDFLAGS = -lm
SRC_COMMON = src/synthetic_data.c

all: bin/smogcast_serial bin/smogcast_omp

bin/smogcast_serial: src/smogcast_serial.c $(SRC_COMMON) src/smogcast.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/smogcast_serial.c $(SRC_COMMON) $(LDFLAGS)

bin/smogcast_omp: src/smogcast_omp.c $(SRC_COMMON) src/smogcast.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/smogcast_omp.c $(SRC_COMMON) $(LDFLAGS)

clean:
	rm -rf bin/*
