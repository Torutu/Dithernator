# Shell — use PowerShell on Windows
SHELL         = powershell.exe
.SHELLFLAGS   = -NoProfile -NonInteractive -Command

# ── Target Names ────────────────────────────────────────────────────────────
NAME_WINDOWS  = win_dithernator.exe
NAME_GUI      = win_dithernator_gui.exe

# ── Compilers ────────────────────────────────────────────────────────────────
# On Windows (MSYS2 / MinGW-w64): g++
# For Linux cross-compile change to: x86_64-w64-mingw32-g++
CC            = g++

# ── Compiler Flags ───────────────────────────────────────────────────────────
CFLAGS        = -w -std=c++17 -I./inc -I./inc/imgui
LDFLAGS       = -static-libgcc -static-libstdc++ -lstdc++ -lm -lmingw32 -lgcc

# ── SDL2 paths ───────────────────────────────────────────────────────────────
# Default assumes MSYS2 at C:/msys64. Adjust SDL2_PREFIX if installed elsewhere.
# Install SDL2: pacman -S mingw-w64-x86_64-SDL2  (in MSYS2 MinGW64 shell)
SDL2_PREFIX   = C:/msys64/mingw64
SDL2_CFLAGS   = -I$(SDL2_PREFIX)/include/SDL2 -Dmain=SDL_main
SDL2_LIBS     = -L$(SDL2_PREFIX)/lib -lSDL2main -lSDL2
LDFLAGS_GUI   = $(SDL2_LIBS) -lcomdlg32 $(LDFLAGS) -mwindows

# ── CLI Sources ──────────────────────────────────────────────────────────────
SRC           = src/main.cpp src/minunDither.cpp
OBJ_DIR       = obj_win
OBJ           = $(SRC:src/%.cpp=$(OBJ_DIR)/%.o)

# ── GUI Sources ──────────────────────────────────────────────────────────────
SRC_GUI       = src/main_gui.cpp src/gui.cpp src/minunDither.cpp \
                inc/imgui/imgui.cpp inc/imgui/imgui_draw.cpp \
                inc/imgui/imgui_tables.cpp inc/imgui/imgui_widgets.cpp \
                inc/imgui/backends/imgui_impl_sdl2.cpp \
                inc/imgui/backends/imgui_impl_sdlrenderer2.cpp
OBJ_DIR_GUI   = obj_gui
OBJ_GUI       = $(patsubst %.cpp,$(OBJ_DIR_GUI)/%.o,$(notdir $(SRC_GUI)))

# ── Default target ───────────────────────────────────────────────────────────
all: windows

windows: $(NAME_WINDOWS)

gui: $(NAME_GUI)

# ── Create object directories ─────────────────────────────────────────────────
$(OBJ_DIR):
	@ New-Item -ItemType Directory -Force -Path '$(OBJ_DIR)' | Out-Null

$(OBJ_DIR_GUI):
	@ New-Item -ItemType Directory -Force -Path '$(OBJ_DIR_GUI)' | Out-Null

# ── Link: CLI ─────────────────────────────────────────────────────────────────
$(NAME_WINDOWS): $(OBJ_DIR) $(OBJ)
	@ Write-Host -ForegroundColor Magenta 'Linking $(NAME_WINDOWS)...'
	@ & $(CC) $(CFLAGS) -o $(NAME_WINDOWS) $(OBJ) $(LDFLAGS); if ($$LASTEXITCODE -ne 0) { exit 1 }
	@ Write-Host -ForegroundColor Green 'Done!'

# ── Link: GUI ─────────────────────────────────────────────────────────────────
$(NAME_GUI): $(OBJ_DIR_GUI) $(OBJ_GUI)
	@ Write-Host -ForegroundColor Magenta 'Linking $(NAME_GUI)...'
	@ & $(CC) $(CFLAGS) $(SDL2_CFLAGS) -o $(NAME_GUI) $(OBJ_GUI) $(LDFLAGS_GUI); if ($$LASTEXITCODE -ne 0) { exit 1 }
	@ Write-Host -ForegroundColor Green 'Done!'

# ── Compile: CLI ──────────────────────────────────────────────────────────────
$(OBJ_DIR)/%.o: src/%.cpp | $(OBJ_DIR)
	@ Write-Host -ForegroundColor Cyan '  CC  $<'
	@ & $(CC) $(CFLAGS) -DNDEBUG -c $< -o $@; if ($$LASTEXITCODE -ne 0) { exit 1 }

# ── Compile: GUI (src/) ───────────────────────────────────────────────────────
$(OBJ_DIR_GUI)/%.o: src/%.cpp | $(OBJ_DIR_GUI)
	@ Write-Host -ForegroundColor Cyan '  CC  $<'
	@ & $(CC) $(CFLAGS) $(SDL2_CFLAGS) -DNDEBUG -c $< -o $@; if ($$LASTEXITCODE -ne 0) { exit 1 }

# ── Compile: GUI (inc/imgui/) ─────────────────────────────────────────────────
$(OBJ_DIR_GUI)/%.o: inc/imgui/%.cpp | $(OBJ_DIR_GUI)
	@ Write-Host -ForegroundColor Cyan '  CC  $<'
	@ & $(CC) $(CFLAGS) $(SDL2_CFLAGS) -DNDEBUG -c $< -o $@; if ($$LASTEXITCODE -ne 0) { exit 1 }

# ── Compile: GUI (inc/imgui/backends/) ───────────────────────────────────────
$(OBJ_DIR_GUI)/%.o: inc/imgui/backends/%.cpp | $(OBJ_DIR_GUI)
	@ Write-Host -ForegroundColor Cyan '  CC  $<'
	@ & $(CC) $(CFLAGS) $(SDL2_CFLAGS) -DNDEBUG -c $< -o $@; if ($$LASTEXITCODE -ne 0) { exit 1 }

# ── Clean ─────────────────────────────────────────────────────────────────────
clean:
	@ Write-Host -ForegroundColor Red 'Removing $(OBJ_DIR)...'
	@ Remove-Item -Recurse -Force -ErrorAction SilentlyContinue '$(OBJ_DIR)'
	@ Write-Host -ForegroundColor Red 'Removing $(OBJ_DIR_GUI)...'
	@ Remove-Item -Recurse -Force -ErrorAction SilentlyContinue '$(OBJ_DIR_GUI)'

fclean: clean
	@ Write-Host -ForegroundColor Red 'Removing binaries...'
	@ '$(NAME_WINDOWS)', '$(NAME_GUI)' | ForEach-Object { Remove-Item -Force -ErrorAction SilentlyContinue $$_ }

re: fclean all

.PHONY: all windows gui clean fclean re
