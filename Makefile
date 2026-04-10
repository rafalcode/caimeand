CC=gcc
CPP=g++
CFLAGS=-g -Wall
SPECLIBS=-lcairo -lm
ARCHPANGINCS=-I/usr/include/pango-1.0 -I/usr/include/glib-2.0 -I/usr/lib/glib-2.0/include -I/usr/include/harfbuzz -I/usr/include/fribidi -I/usr/include/freetype2 -I/usr/include/libpng16 -I/usr/include/cairo -I/usr/include/pixman-1
ARCHPANGLIBS=-lpangocairo-1.0 -lpango-1.0 -lgobject-2.0 -lglib-2.0 -lharfbuzz -lcairo -lm

define PROG_WITH_PNG_OUTPUT
	${CC} ${CFLAGS} -o $@ $^ ${SPECLIBS}
	./$@
	feh $@.png
endef

define PROG_WITH_SVG_OUTPUT
	${CC} ${CFLAGS} -o $@ $^ ${SPECLIBS}
	./$@
	rsvg-convert $@.svg -b white -o $@.png
	feh $@.png
endef

define PROG_WITH_PANGOCAIRO
	${CC} ${CFLAGS} ${ARCHPANGINCS} -o $@ $^ ${ARCHPANGLIBS}
	./$@ $@.png
	feh $@.png
endef

# below included file defines the $EXECUTABLES var.
include executables.mk

# source files beginning
s%: s%.c
	$(PROG_WITH_PNG_OUTPUT)

.PHONY: clean

clean:
	rm -f ${EXECUTABLES}
