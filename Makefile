CC = gcc
CFLAGS = -O2 -std=c11 -Wall -fopenmp
LDFLAGS = -lm

all: bin/smogcast_serial bin/smogcast_omp bin/smog_inputs

bin/smogcast_serial: src/smogcast_serial.c src/smog_common.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/smogcast_serial.c $(LDFLAGS)

bin/smogcast_omp: src/smogcast_omp.c src/smog_common.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/smogcast_omp.c $(LDFLAGS)

bin/smog_inputs: src/smog_inputs.c src/smog_common.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ src/smog_inputs.c $(LDFLAGS)

clean:
	rm -rf bin/*
