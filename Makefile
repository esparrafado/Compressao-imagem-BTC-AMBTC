CC = gcc
CFLAGS = -O2 -Wall -Iarquivos_c/pontoh
LIBS = -lm

OBJDIR = pontoo
SRCDIR = arquivos_c
INCDIR = arquivos_c/pontoh

all: encoder decoder avaliador

# Executáveis
encoder: $(OBJDIR)/encoder.o $(OBJDIR)/pgm.o $(OBJDIR)/bitstream.o $(OBJDIR)/btc.o
	$(CC) $(CFLAGS) -o encoder $^ $(LIBS)

decoder: $(OBJDIR)/decoder.o $(OBJDIR)/pgm.o $(OBJDIR)/bitstream.o $(OBJDIR)/btc.o
	$(CC) $(CFLAGS) -o decoder $^ $(LIBS)

avaliador: $(OBJDIR)/avaliador.o $(OBJDIR)/pgm.o
	$(CC) $(CFLAGS) -o avaliador $^ $(LIBS)

# Criação da pasta de objetos
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Arquivos objeto
$(OBJDIR)/encoder.o: $(SRCDIR)/encoder.c $(INCDIR)/pgm.h $(INCDIR)/bitstream.h $(INCDIR)/btc.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/decoder.o: $(SRCDIR)/decoder.c $(INCDIR)/pgm.h $(INCDIR)/bitstream.h $(INCDIR)/btc.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/avaliador.o: $(SRCDIR)/avaliador.c $(INCDIR)/pgm.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/pgm.o: $(SRCDIR)/pgm.c $(INCDIR)/pgm.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/bitstream.o: $(SRCDIR)/bitstream.c $(INCDIR)/bitstream.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/btc.o: $(SRCDIR)/btc.c $(INCDIR)/btc.h $(INCDIR)/pgm.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJDIR)/*.o encoder decoder avaliador

.PHONY: all clean