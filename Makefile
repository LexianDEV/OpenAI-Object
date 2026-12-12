# SPDX-FileCopyrightText: 2026 LexianDEV
# SPDX-License-Identifier: MIT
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
# Clickteam Extension SDK headers. They are not in this repository: `make sdk`
# downloads them from https://github.com/ClickteamLLC/windows into sdk/ and
# writes lower-case aliases into build/sdk-include/ (see tools/fetch_sdk.py).
SDKINC=-Ibuild/sdk-include -Isdk/Inc

sdk:
	python3 tools/fetch_sdk.py

build/Ext.res.o: Ext.rc resource.h sdk
	python3 tools/check_version.py
	python3 tools/check_registration.py
	python3 tools/check_action_metadata.py
	python3 tools/check_expression_metadata.py
	mkdir -p build && $(WINDRES) -Iinclude -Isrc $(SDKINC) -I. Ext.rc -O coff -o $@

mfx: build/Ext.res.o
	mkdir -p build && $(MFXCXX) -std=c++17 -Iinclude -Isrc $(SDKINC) -D_WIN32 -shared $(MFXSRC) build/Ext.res.o OpenAI.def -Wl,--out-implib,build/OpenAI.a -Wl,--add-stdcall-alias -o build/OpenAI.mfx -lwinhttp -static-libgcc -static-libstdc++
	@python3 tools/verify_mfx_menus.py build/OpenAI.mfx
	@python3 tools/verify_mfx_exports.py build/OpenAI.mfx
	@python3 tools/verify_mfx_images.py build/OpenAI.mfx

# Run_Only build: same sources, same .def/exports, compiled with -DRUN_ONLY so
# the editor-only block in src/Edittime.cpp (A/C/E menu/title/string metadata
# used only by Fusion's Frame/Event editors, guarded by
# "#if !defined(RUN_ONLY)") is compiled out. This mirrors the SDK's own
# Run_Only|Win32 config in sdk/Extensions/Template/Template.vcproj, which
# defines RUN_ONLY and keeps every source file in the build (it does not drop
# Edittime.cpp/Runtime.cpp from compilation). Output goes under
# Data/Runtime/Unicode, matching where Fusion looks for the runtime extension
# when it embeds extensions into a compiled EXE.
build/Ext.res.run_only.o: Ext.rc resource.h sdk
	mkdir -p build && $(WINDRES) -DRUN_ONLY -Iinclude -Isrc $(SDKINC) -I. Ext.rc -O coff -o $@

mfx-run-only: build/Ext.res.run_only.o
	mkdir -p "Data/Runtime/Unicode"
	$(MFXCXX) -std=c++17 -DRUN_ONLY -Iinclude -Isrc $(SDKINC) -D_WIN32 -shared $(MFXSRC) build/Ext.res.run_only.o OpenAI.def -Wl,--out-implib,build/OpenAI.run_only.a -Wl,--add-stdcall-alias -o "Data/Runtime/Unicode/OpenAI.mfx" -lwinhttp -static-libgcc -static-libstdc++
	@python3 tools/verify_mfx_exports.py "Data/Runtime/Unicode/OpenAI.mfx"
	@python3 tools/verify_mfx_images.py "Data/Runtime/Unicode/OpenAI.mfx"
	@python3 tools/verify_run_only.py build/OpenAI.mfx "Data/Runtime/Unicode/OpenAI.mfx"

# Builds both the editor .mfx (build/OpenAI.mfx, installed under Fusion's
# Extensions/Unicode) and the Run_Only .mfx (Data/Runtime/Unicode/OpenAI.mfx,
# used when Fusion embeds the extension into a compiled standalone app).
mfx-all: mfx mfx-run-only

# End-user release archive. Structure and exclusions are verified by the script.
package: mfx-all
	python3 tools/package_release.py dist

clean:
	$(RM) -r build dist "Data"

# Also removes the downloaded Clickteam SDK.
distclean: clean
	$(RM) -r sdk

.PHONY: all sdk mfx mfx-run-only mfx-all clean distclean check-registration package
