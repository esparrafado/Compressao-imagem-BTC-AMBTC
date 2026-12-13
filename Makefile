CC = gcc
CFLAGS = -O2

all: encoder decoder avaliador

encoder: encoder.o pgm.o bitstream.o btc.o
	$(CC) $(CFLAGS) -o encoder encoder.o pgm.o bitstream.o btc.o -lm

decoder: decoder.o pgm.o bitstream.o btc.o
	$(CC) $(CFLAGS) -o decoder decoder.o pgm.o bitstream.o btc.o -lm

avaliador: avaliador.o pgm.o
	$(CC) $(CFLAGS) -o avaliador avaliador.o pgm.o -lm

encoder.o: encoder.c pgm.h bitstream.h btc.h
	$(CC) $(CFLAGS) -c encoder.c

decoder.o: decoder.c pgm.h bitstream.h btc.h
	$(CC) $(CFLAGS) -c decoder.c

avaliador.o: avaliador.c pgm.h
	$(CC) $(CFLAGS) -c avaliador.c

pgm.o: pgm.c pgm.h
	$(CC) $(CFLAGS) -c pgm.c

bitstream.o: bitstream.c bitstream.h
	$(CC) $(CFLAGS) -c bitstream.c

btc.o: btc.c btc.h pgm.h
	$(CC) $(CFLAGS) -c btc.c

clean:
	rm -f *.o encoder decoder avaliador
