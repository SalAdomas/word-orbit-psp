TARGET = WordOrbit
OBJS = main.o
CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu11
BUILD_PRX = 1
LIBS = -lpspaudio -lpsprtc
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Word Orbit
PSP_EBOOT_ICON = generated/ICON0.PNG
PSP_EBOOT_PIC1 = generated/PIC1.PNG
PSP_LARGE_MEMORY = 0
ifneq ($(MAKECMDGOALS),test)
PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
endif

main.o: points.h game.h draw.h generated/data.h
generated/data.h: generate.py ladder.py assets/common.txt assets/links.txt assets/ladder.txt assets/answers.txt assets/guesses.txt assets/Inter.ttf
	python3 generate.py

.PHONY: test package
HOST_CC ?= cc
test: generated/data.h
	mkdir -p build/test
	$(HOST_CC) -std=gnu11 -Wall -Wextra -O2 tests.c -o build/test/tests
	cd build/test && ./tests

package: EBOOT.PBP
	python3 package.py

EBOOT.PBP: generated/data.h
