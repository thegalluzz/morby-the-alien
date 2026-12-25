# Makefile

# Compilers
GCC = gcc
EMCC = emcc

# GCC Compiler flags
CFLAGS = -O1 -Wall -std=c99 -Wno-missing-braces
# EMCC Compiler flags
WEB_FLAGS = -O2 -s USE_GLFW=3 -s ALLOW_MEMORY_GROWTH=1 -DPLATFORM_WEB --shell-file src/shell.html
WEB_ASSETS = $(addprefix assets/,alien.png title.png letters.png marsh.png lock.png starbase.png \
             boneyard.png inferno.png skies.png cast.bin campaign.bin starbase.bin cinema.bin arsenal.bin sluice.bin levels.bin)

# Include and libraries paths
INCLUDES = -I ./include/
LIBS = -L lib/win_64 -lraylib -lopengl32 -lgdi32 -lwinmm
WEB_LIBS = -L ./lib/webassembly/ -lraylib

# Source and output
SRC = ./src/main.c ./src/floodgate.c ./src/missions.c ./src/arsenal.c ./src/scene.c ./src/interface.c ./src/cinema.c \
       ./src/screen.c ./src/audio.c ./src/bank.c ./src/score.c ./src/arcade.c ./src/heavy.c ./src/chase.c ./src/sluice.c
OUT = builds/windows/game.exe
WEB_OUT = ./builds/web/game.html

# Default rule
all: windows web
	
.PHONY: all windows web check clean
builds/windows builds/web:
ifeq ($(OS),Windows_NT)
	@mkdir "$(subst /,\,$@)"
else
	@mkdir -p "$@"
endif
windows: | builds/windows
	$(GCC) $(SRC) -o $(OUT) $(CFLAGS) $(INCLUDES) $(LIBS)
check: | builds/windows
	$(GCC) tests/campaign.c $(filter-out ./src/main.c,$(SRC)) -o builds/windows/check.exe $(CFLAGS) $(INCLUDES) -Isrc $(LIBS)
	builds/windows/check.exe
web: | builds/web
	$(EMCC) $(SRC) -o $(WEB_OUT) $(INCLUDES) $(WEB_LIBS) $(WEB_FLAGS) $(foreach asset,$(WEB_ASSETS),--preload-file $(asset))
clean:
	rm -f $(OUT) builds/windows/check.exe $(WEB_OUT) $(WEB_OUT:.html=.data) $(WEB_OUT:.html=.wasm) $(WEB_OUT:.html=.js)
