# Shortcuts for building stomp. The build itself is CMake's (CMakePresets.json); this file
# strings the steps together and fetches Emscripten when the WebAssembly build needs it.
#
#   make           the C++ library and the stomp tool, and the web editor (build/web)
#   make help      every target
#
# Needs CMake 3.21 or later, Ninja, GCC or Clang, git and Node.js. The WebAssembly build
# also needs Python 3, and the first time downloads the Emscripten build that
# tools/emscripten.lock pins (about 250 MB, its hash checked) into EMSDK_DIR.

## make [TARGET...] [NAME=VALUE...]
##
## Settings: EMSDK_DIR, where Emscripten goes (~/.cache/stomp-emscripten); PREFIX, where
##           install puts stomp (/usr/local); PORT, serve's port (8000); NODE (node);
##           DIST_FLAGS, CMake options for dist
##
## Targets:
EMSDK_DIR ?= $(if $(XDG_CACHE_HOME),$(XDG_CACHE_HOME),$(HOME)/.cache)/stomp-emscripten
PREFIX    ?= /usr/local
PORT      ?= 8000
NODE      ?= node

EMSDK_ABS  := $(abspath $(EMSDK_DIR))
EMSCRIPTEN := $(EMSDK_ABS)/install/emscripten
WITH_EM    := PATH="$(EMSCRIPTEN):$$PATH"
WEB        := build/web
DIST       := build/dist
VERSION    := $(shell sed -n 's/^project(stomp VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)

# Release archives: the tool linked statically on Linux and Windows; on a Mac, a universal
# binary (arm64 and x86-64) for macOS 13.3 and later
ifeq ($(shell uname -s),Darwin)
  DIST_FLAGS ?= "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=13.3
else
  DIST_FLAGS ?= -DSTOMP_STATIC_TOOL=ON
endif

# One target at a time (several write the same files); Ninja builds each in parallel.
.NOTPARALLEL:
.DEFAULT_GOAL := all
.PHONY: all lib web engine site bundle emscripten test test-js test-wasm debug compare check check-wasm \
        dist dist-web install serve clean clean-emscripten help

## all: the C++ library and the stomp tool, and the web editor (the default)
all: lib web

## lib: the C++ library and the stomp tool, in build/native-release
lib:
	@test -f build/native-release/CMakeCache.txt || cmake --preset native-release
	cmake --build --preset native-release

## web: the editor's engine rebuilt (engine), then build/web to deploy (site)
web: engine site

## engine: the editor's WebAssembly engine, demo/js/stomp-core.js, built with Emscripten
engine: emscripten
	@test -f build/wasm-release/CMakeCache.txt || $(WITH_EM) emcmake cmake --preset wasm-release
	$(WITH_EM) cmake --build --preset wasm-release

## site: build/web to deploy, with the engine demo/js has: the site (index.html, style.css,
##        js/) and stomp.html, the editor in one file. Needs no Emscripten.
site:
	rm -rf $(WEB) && mkdir -p $(WEB)
	$(NODE) demo/tools/build.mjs --bundle $(WEB)/stomp.html
	cp demo/index.html demo/style.css $(WEB)/
	cp -R demo/js $(WEB)/js
	@echo "$(WEB): the editor's site, and stomp.html on its own"

## bundle: just the one-file editor, build/web/stomp.html
bundle:
	@mkdir -p $(WEB)
	$(NODE) demo/tools/build.mjs --bundle $(WEB)/stomp.html

## emscripten: download and set up the pinned Emscripten, unless EMSDK_DIR has it
emscripten:
	@tools/get-emscripten.sh "$(EMSDK_ABS)"

## test: the C++ tests, and the editor's (test-js)
test: lib web test-js
	ctest --preset native-release

## test-js: the editor's tests, the generated files and the model snapshot, on the engine
##          demo/js has
test-js:
	$(NODE) --test demo/test/*.test.mjs
	$(NODE) demo/tools/build.mjs --check
	$(NODE) demo/tools/snapshot.mjs

## test-wasm: the C++ tests and the stomp tool built as WebAssembly, run in Node
test-wasm: emscripten
	@test -f build/wasm-test/CMakeCache.txt || $(WITH_EM) emcmake cmake --preset wasm-test
	$(WITH_EM) cmake --build --preset wasm-test
	$(WITH_EM) ctest --preset wasm-test

## debug: a debug build with AddressSanitizer and UndefinedBehaviorSanitizer, and its tests
debug:
	@test -f build/native-debug/CMakeCache.txt || cmake --preset native-debug
	cmake --build --preset native-debug
	ctest --preset native-debug

## compare: the native tool against the WebAssembly one on the test corpus, and their math
compare: lib test-wasm
	$(NODE) tests/compare/compare.mjs $(if $(wildcard build/compare/recorded.jsonl),,--record)
	$(NODE) tests/compare/math.mjs 2000000

## check-wasm: build the WebAssembly engine afresh and compare it with demo/js/stomp-core.js
check-wasm: emscripten
	$(WITH_EM) tools/check-wasm.sh

## check: everything above
check: test test-wasm debug compare check-wasm

## dist: a release archive for this computer, built and tested, in build/dist:
##        stomp-VERSION-PLATFORM.tar.gz (.zip on Windows) with the library, its header and
##        the tool (static on Linux and Windows; on a Mac, universal, for macOS 13.3 and later)
dist:
	cmake -S . -B $(DIST)-build -G Ninja -DCMAKE_BUILD_TYPE=Release $(DIST_FLAGS)
	cmake --build $(DIST)-build
	ctest --test-dir $(DIST)-build --output-on-failure
	cpack --config $(DIST)-build/CPackConfig.cmake -B $(DIST)
	rm -rf $(DIST)/_CPack_Packages

## dist-web: the web editor for a release, in build/dist: stomp-web-VERSION.zip (the site)
##           and stomp-VERSION.html (the editor in one file)
dist-web: site
	rm -rf build/dist-web && mkdir -p build/dist-web $(DIST)
	cp -R $(WEB) build/dist-web/stomp-web-$(VERSION)
	cd build/dist-web && cmake -E tar cf ../dist/stomp-web-$(VERSION).zip --format=zip stomp-web-$(VERSION)
	cp $(WEB)/stomp.html $(DIST)/stomp-$(VERSION).html

## install: the library, its header and the stomp tool, into PREFIX (/usr/local)
install: lib
	cmake --install build/native-release --prefix "$(PREFIX)"

## serve: the editor at http://localhost:PORT (8000), with the engine demo/js has
serve: site
	cd $(WEB) && python3 -m http.server $(PORT)

## clean: remove build/ (EMSDK_DIR stays)
clean:
	rm -rf build

## clean-emscripten: remove the downloaded Emscripten
clean-emscripten:
	rm -rf "$(EMSDK_ABS)"

## help: this list
help:
	@sed -n 's/^## \{0,1\}//p' $(MAKEFILE_LIST) | sed 's/^\([a-z-]*\): /  \1: /'
