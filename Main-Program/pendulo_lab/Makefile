CC      ?= gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra -Werror -Iinclude -Ithird_party
NKFLAGS := -std=c11 -O2 -Iinclude -Ithird_party -Wno-unused-parameter -Wno-sign-compare -Wno-missing-field-initializers -Wno-unused-but-set-variable

SDL_CFLAGS := $(shell pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags)

ifeq ($(OS),Windows_NT)
  EXT        := .exe
  WIN_STATIC ?= 1
  TEST_LDFLAGS := -static-libgcc
  ifeq ($(WIN_STATIC),1)
    SDL_LIBDIR := $(shell pkg-config --variable=libdir sdl2 2>/dev/null)
    SDL_LIBS   := $(if $(SDL_LIBDIR),-L$(SDL_LIBDIR)) -static-libgcc -lmingw32 \
                  -Wl,-Bstatic -lSDL2main -lSDL2 -liconv -Wl,-Bdynamic \
                  -mwindows -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 \
                  -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi \
                  -lshell32 -ldinput8
  else
    SDL_LIBS   := $(shell pkg-config --libs sdl2 2>/dev/null || sdl2-config --libs)
  endif
else
  EXT          :=
  TEST_LDFLAGS :=
  SDL_LIBS     := $(shell pkg-config --libs sdl2 2>/dev/null || sdl2-config --libs)
endif

APP_BIN  := pendulo_lab$(EXT)
TEST_BIN := test_suite$(EXT)

CORE_OBJS := build/physics.o build/integrators.o build/telemetry.o build/validators.o
UI_OBJS   := build/nk_impl.o build/ui_sdl.o build/main.o

.PHONY: all test smoke verify-exe run clean

all: $(APP_BIN) $(TEST_BIN)

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

build/nk_impl.o: src/nk_impl.c | build
	$(CC) $(NKFLAGS) $(SDL_CFLAGS) -c $< -o $@

$(APP_BIN): $(CORE_OBJS) $(UI_OBJS)
	$(CC) $^ $(SDL_LIBS) -lm -o $@

$(TEST_BIN): $(CORE_OBJS) tests/test_suite.c
	$(CC) $(CFLAGS) $^ $(TEST_LDFLAGS) -lm -o $@

test: $(TEST_BIN)
	./$(TEST_BIN)

smoke: $(APP_BIN)
	./$(APP_BIN) --smoke-test

verify-exe: $(APP_BIN)
ifeq ($(OS),Windows_NT)
	@echo "=== Verificando tabla de importaciones PE ($(APP_BIN)) ==="
	@if objdump -p $(APP_BIN) | grep -iE "DLL Name:.*(SDL2|SDL3|libiconv|libgcc|libwinpthread)"; then \
		echo "ERROR: Se detectaron DLLs externas de MSYS2 en $(APP_BIN)"; exit 1; \
	else \
		echo "OK: $(APP_BIN) depende unicamente de DLLs nativas de Windows."; \
	fi
	@echo "=== Verificando --smoke-test con PATH sanitizado (sin MSYS2) ==="
	@env -i PATH="/c/Windows/System32:/c/Windows" SYSTEMROOT="C:\\Windows" WINDIR="C:\\Windows" ./$(APP_BIN) --smoke-test
else
	./$(APP_BIN) --smoke-test
endif

run: $(APP_BIN)
	./$(APP_BIN)

clean:
	rm -rf build $(APP_BIN) $(TEST_BIN)
