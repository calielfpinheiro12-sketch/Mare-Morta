# Maré Morta | Autoria: calielfpinheiro12-sketch
CC ?= cc
CFLAGS ?= -O2
mare-morta: src/mare.c src/platform.h src/art.h src/icon.h src/xkeys.h src/music.h
	$(CC) $(CFLAGS) -std=c11 -fexec-charset=ISO-8859-1 src/mare.c -o $@ -Wl,-l:libSDL2-2.0.so.0 -lm -ldl
