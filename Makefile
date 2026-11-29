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
##           install puts stomp (/usr/local); PORT, serve's port (8000); NODE (node)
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

# One target at a time (several write the same files); Ninja builds each in parallel.
.NOTPARALLEL:
.DEFAULT_GOAL := all
.PHONY: all lib web bundle emscripten test test-wasm debug compare check check-wasm install serve clean clean-emscripten help

## all: the C++ library and the stomp tool, and the web editor (the default)
all: lib web

## lib: the C++ library and the stomp tool, in build/native-release
lib:
	@test -f build/native-release/CMakeCache.txt || cmake --preset native-release
	cmake --build --preset native-release

## web: the editor's WebAssembly engine and generated files, then build/web to deploy:
##        the site (index.html, style.css, js/) and stomp.html, the editor in one file
web: emscripten
	@test -f build/wasm-release/CMakeCache.txt || $(WITH_EM) emcmake cmake --preset wasm-release
	$(WITH_EM) cmake --build --preset wasm-release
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

## test: the C++ tests, the editor's tests, the generated files and the model snapshot
test: lib web
	ctest --preset native-release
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

## install: the library, its header and the stomp tool, into PREFIX (/usr/local)
install: lib
	cmake --install build/native-release --prefix "$(PREFIX)"

## serve: the editor at http://localhost:PORT (8000)
serve: web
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
