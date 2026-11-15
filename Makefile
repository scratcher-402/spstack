LIBS = lib/spdebug2/spdebug.h
.PHONY: all clean

all: $(LIBS)

lib/spdebug2/spdebug.h:
	cd lib/spdebug2 && bash ./build.sh
