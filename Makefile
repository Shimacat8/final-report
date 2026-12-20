# 用法：
#   mingw32-make         編譯 game.exe
#   mingw32-make run     編譯並執行
#   mingw32-make test    編譯並執行邏輯測試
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

.PHONY: all run test clean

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

clean:
	if exist build rmdir /S /Q build
	if exist game.exe del /Q game.exe
	if exist glfw3.dll del /Q glfw3.dll

-include $(wildcard build/*.d)
