# 用法：
#   mingw32-make         編譯 game.exe
#   mingw32-make run     編譯並執行
#   mingw32-make test    編譯並執行邏輯測試
#   mingw32-make dist    打包成 dist\Runner.zip，解壓縮就能玩，不需要 MSYS2
#   mingw32-make clean   刪除編譯產物

# 固定使用 cmd，從 PowerShell 或 Git Bash 執行結果才會一致
SHELL := cmd.exe
.SHELLFLAGS := /C

CC     := gcc
CFLAGS := -std=c11 -Wall -Wextra -g -O2 -MMD -MP
# raylib 與 gcc 的函式庫靜態連結。MSYS2 的 raylib 只能搭配 DLL 版的 glfw，
# 所以 glfw3.dll 會複製到 game.exe 旁邊，打包時要一起附上。
LDLIBS := -static -lraylib -l:libglfw3.dll.a -lopengl32 -lgdi32 -lwinmm -limm32
GLFW_DLL := $(dir $(shell $(CC) -print-file-name=libglfw3.dll.a))../bin/glfw3.dll

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=build/%.o)

# 測試刻意不連結 raylib：這些檔案若用到 raylib，測試就會編譯失敗
TEST_OBJS := build/test_game.o build/game.o build/shop.o build/save.o build/settings.o

.PHONY: all run test dist clean

all: game.exe glfw3.dll

run: all
	.\game.exe

test: build/test_game.exe
	.\build\test_game.exe

game.exe: $(OBJS)
	$(CC) $^ -o $@ $(LDLIBS)

glfw3.dll:
	copy /Y "$(subst /,\,$(GLFW_DLL))" glfw3.dll

build/test_game.exe: $(TEST_OBJS)
	$(CC) $^ -o $@ -static

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: tests/%.c | build
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

build:
	mkdir build

# 打包：玩家只需要 game.exe、glfw3.dll 和音效，附上 README 與素材授權。
# game.exe 去掉除錯資訊變小。用 Windows 10/11 內建的 tar 壓縮成 zip（寫完整路徑，避免用到 MSYS2 的 tar）；
# PowerShell 5.1 的 Compress-Archive 會在 zip 裡用反斜線當路徑，有些解壓縮程式會解錯
DIST := dist\Runner

dist: all
	if exist dist rmdir /S /Q dist
	mkdir $(DIST)\assets\sounds
	copy /Y game.exe $(DIST) >NUL
	strip $(DIST)\game.exe
	copy /Y glfw3.dll $(DIST) >NUL
	copy /Y README.md $(DIST) >NUL
	copy /Y assets\CREDITS.md $(DIST)\assets >NUL
	copy /Y assets\sounds\* $(DIST)\assets\sounds >NUL
	"%SystemRoot%\System32\tar.exe" -a -c -f dist\Runner.zip -C dist Runner
	@echo Packed dist\Runner.zip

clean:
	if exist build rmdir /S /Q build
	if exist game.exe del /Q game.exe
	if exist glfw3.dll del /Q glfw3.dll
	if exist dist rmdir /S /Q dist

-include $(wildcard build/*.d)
