<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logo/stomp-logo-dark.svg">
    <img alt="stomp" src="docs/logo/stomp-logo.svg" width="250">
  </picture>
</h1>

A small language for describing PCB footprints. One `.stomp` file gives you the
**2D land pattern** (copper, mask, paste, silk, courtyard, assembly) and, if you want
it, a **3D model** of the part.


##  Building

The engine is a C++20 library in [`src/`](src/), built with CMake, and `stomp` is its
command-line tool. The editor runs the same C++ compiled to WebAssembly. To build both:

```sh
make                 # build the library and wasm web editor
```

You can also try:

```sh
make test            # unit tests 
make help            # might be helpful, no guarantees though
```

That needs CMake 3.21 or later, Ninja, GCC or Clang (Xcode on macOS),
git and Node.js. It's built and tested with GCC 13, Clang, and Emscripten 7. 
The WebAssembly build also needs Python 3, and the first `make` downloads 
Emscripten [`tools/emscripten.lock`](tools/emscripten.lock).

CMake fetches the three dependencies from their repositories, each pinned to the commit
of a release ([`cmake/Dependencies.cmake`](cmake/Dependencies.cmake)): 
- [PEGTL](https://github.com/taocpp/PEGTL) 3.2.7, the parser library
- [fast_float](https://github.com/fastfloat/fast_float) 8.3.3, which reads decimal numbers
  (as `std::from_chars` does, but Apple's C++ library has that only from macOS 26)
- [openlibm](https://github.com/JuliaMath/openlibm) 0.8.8, whose sine, cosine and arc
  functions are compiled into stomp.

Withth openlibm built-in, every platform and the browser compute the same numbers, 
so the tool and the editor give the same footprints, bit for bit*.

### CLI Tool
The tool checks files, writes KiCad libraries and exports 3D models:

```sh
stomp check parts.stomp                      # problems, as FILE:LINE:COLUMN: error: MESSAGE
stomp build parts.stomp -o Parts.pretty      # a KiCad 9 library, each 3D model embedded
stomp model parts.stomp --footprint SOIC-8 --vrml soic8.wrl --stl soic8.stl
```

### Using the library

```cpp
#include <stomp/stomp.hpp>

const stomp::Compiled out = stomp::compile(text);    // UTF-8 or UTF-16
for (const stomp::Diagnostic& d : out.diagnostics)
  std::printf("%zu:%zu: %s\n", d.line, d.column, d.message.c_str());
for (const stomp::Footprint& fp : out.footprints)
  if (fp.ok()) save(fp.kicad());                     // also fp.vrml() and fp.stl()
```

## Documentation

The same pages open in the editor, under **Tutorial** and **Docs**:

- [Tutorial](docs/tutorial.md): from a two-pad resistor to a library with 3D models, in
  twelve steps you can try as you read.
- [Language reference](docs/reference.md): every statement, with an example.
- [Using stomp](docs/using.md): the editor, your files, 3D and KiCad export.
- [Standard library](stdlib/README.md): the shapes, symbols, packages and colors stomp's
  models are built from.
- [Specification](SPEC.md): the language in full, with the reasons for its choices.
