CXX?=g++
CXXFLAGS=-std=c++17 -Iinclude -Isrc -pthread -Wall -Wextra
CORE=src/openai_core.cpp

all: build/native-tests

build/native-tests: tests/test_core.cpp $(CORE)
	mkdir -p build && $(CXX) $(CXXFLAGS) $^ -o $@
	./build/native-tests

mfx:
	mkdir -p build && i686-w64-mingw32-g++ -std=c++17 -Iinclude -Isrc -Isdk/Inc -D_WIN32 -shared src/Main.cpp src/General.cpp src/Edittime.cpp src/openai_core.cpp src/http_transport.cpp -Wl,--out-implib,build/OpenAI.a -Wl,--add-stdcall-alias -o build/OpenAI.mfx -lwinhttp -static-libgcc -static-libstdc++

clean:
	$(RM) -r build

.PHONY: all mfx clean
