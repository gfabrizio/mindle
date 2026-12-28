CFLAGS = -std=c11 -O2 -Wall -Wextra -Ivendor
COMMON = src/mindle.c src/client.c src/network.c src/protocol.c
CORE = src/contact.h src/client.h assets/en.inc assets/logo.inc $(COMMON) src/mindle.h vendor/stb_truetype.h
FB = .local/FBInk
ARM = .local/tools/ziglang/zig cc -target arm-linux-musleabi -mcpu=cortex_a8 -static
I2C = $(FB)/i2c-tools
SCALE = $(FB)/qimagescale/qimagescale.c

.PHONY: all run test readers coverage
all: build/mindle

build:
	mkdir -p build

build/mindle: src/desktop.c $(CORE) | build
	$(CC) $(CFLAGS) src/desktop.c $(COMMON) -pthread -D_DEFAULT_SOURCE $$(pkg-config --cflags --libs sdl2) -lm -o $@

run: build/mindle
	./build/mindle

test: build/mindle build/client-test
	SDL_VIDEODRIVER=dummy ./build/mindle --test
	python3 tests/fixture.py

readers: build/mindle-kindle build/mindle-kobo

build/kindle.o: DEVICE=-DFBINK_FOR_KINDLE
build/kobo.o build/kindle.o: $(FB)/fbink.c Makefile | build
	cd $(FB) && ../../$(ARM) -O2 -Ii2c-tools/include -DFBINK_MINIMAL \
	    -DFBINK_WITH_IMAGE -DFBINK_WITH_DRAW $(DEVICE) -c fbink.c -o ../../$@

build/mindle-kobo: EXTRA=-I$(I2C)/include $(I2C)/lib/smbus.c
build/mindle-%: build/%.o src/reader.c src/touch.c $(CORE) $(SCALE) | build
	$(ARM) $(CFLAGS) -D_DEFAULT_SOURCE -I$(FB) src/reader.c src/touch.c $(COMMON) -pthread \
	    $(SCALE) $(EXTRA) $< -lm -o $@

build/client-test: tests/client_test.c $(CORE) | build
	$(CC) $(CFLAGS) -Isrc -pthread -D_DEFAULT_SOURCE tests/client_test.c $(COMMON) -lm -o $@

.PHONY: package
package: readers
	sh -n packaging/kobo.sh
	sh -n packaging/kindle.sh
	python3 scripts/package.py
	python3 tests/package_test.py

coverage: | build
	sh scripts/coverage.sh
