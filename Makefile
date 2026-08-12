CXX?=g++
CXXFLAGS=-std=c++17 -Iinclude -Isrc -pthread -Wall -Wextra
CORE=src/openai_core.cpp

all: check-registration build/native-tests

# Fusion resolves menus by numeric resource id, so a swapped MN_ACTIONS /
# MN_CONDITIONS reverses the event-editor categories without any compiler
# error. This static check fails the build if that regresses.
check-registration:
	python3 tools/check_version.py
	python3 tools/check_registration.py
	python3 tools/check_action_metadata.py
	python3 tools/check_expression_metadata.py

build/native-tests: tests/test_core.cpp $(CORE)
	mkdir -p build && $(CXX) $(CXXFLAGS) $^ -o $@
	./build/native-tests

MFXCXX?=i686-w64-mingw32-g++
WINDRES?=i686-w64-mingw32-windres
MFXSRC=src/Main.cpp src/General.cpp src/Edittime.cpp src/openai_core.cpp src/http_transport.cpp

build/Ext.res.o: Ext.rc resource.h
	python3 tools/check_version.py
	python3 tools/check_registration.py
	python3 tools/check_action_metadata.py
	python3 tools/check_expression_metadata.py
	mkdir -p build && $(WINDRES) -Iinclude -Isrc -I. Ext.rc -O coff -o $@

mfx: build/Ext.res.o
	mkdir -p build && $(MFXCXX) -std=c++17 -Iinclude -Isrc -Isdk/Inc -D_WIN32 -shared $(MFXSRC) build/Ext.res.o OpenAI.def -Wl,--out-implib,build/OpenAI.a -Wl,--add-stdcall-alias -o build/OpenAI.mfx -lwinhttp -static-libgcc -static-libstdc++
	@python3 tools/verify_mfx_menus.py build/OpenAI.mfx
	@python3 tools/verify_mfx_exports.py build/OpenAI.mfx
	@python3 tools/verify_mfx_images.py build/OpenAI.mfx

# End-user release archive. Structure and exclusions are verified by the script.
package: mfx
	python3 tools/package_release.py dist

clean:
	$(RM) -r build dist

.PHONY: all mfx clean check-registration package
