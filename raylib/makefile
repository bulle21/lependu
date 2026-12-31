# le pendu avec raylib : make, puis ./pendu-raylib
# raylib est cherchee dans /usr/local ; sinon : make RAYLIB=/autre/dossier

RAYLIB = /usr/local
CC = cc
CFLAGS = -std=gnu99 -O2 -I$(RAYLIB)/include

ifeq ($(shell uname),Darwin)
LIBS = -framework Cocoa -framework IOKit -framework OpenGL -framework QuartzCore -framework CoreFoundation
else
LIBS = -lGL -lm -lpthread -ldl -lrt -lX11
endif

pendu-raylib: pendu-raylib.c
	$(CC) $(CFLAGS) pendu-raylib.c -o pendu-raylib -L$(RAYLIB)/lib -lraylib $(LIBS)

clean mrproper:
	rm -f pendu-raylib

.PHONY: clean mrproper
