# jemalloc, for the native laboratory

The laboratory of Rat Memories measures the real jemalloc 5.4.0, linked into `memlab`, a program of its own beside the game. The game itself, the RatVM and the player's code do not use it.

`CMakeLists.txt` downloads the official release, checks its SHA-256 and compiles its sources. The release has no CMake files, and its headers come from a `configure` script that Windows cannot run by itself. So those headers are kept here, one folder for each system. Those of Linux and Windows are for x86-64; those of macOS serve Apple Silicon and Intel, which differ in the size of a page and little else:

| File | From |
| --- | --- |
| `jemalloc/jemalloc.h`, `internal/jemalloc_preamble.h` | written by `configure` |
| `internal/jemalloc_internal_defs.h` | the same, without its comments and what was undefined |

The options were `--with-jemalloc-prefix=je_ --without-private-namespace --with-lg-vaddr=48 --disable-cxx --without-export`. For Windows, `configure` ran for MinGW, and what differs in Visual C++ follows what the release does for that compiler (`_MSC_VER`). For macOS, `configure` ran on a Mac of each kind, with `--disable-zone-allocator` too: without it, jemalloc would take the place of the system's `malloc`, which the laboratory also measures. Three things were changed by hand: `JEMALLOC_HAVE_MADVISE_COLLAPSE` is off, for older Linux headers, and so are `JEMALLOC_CONFIG_ENV` and `JEMALLOC_CONFIG_FILE`, so that nothing outside the game changes what is measured.

On other systems `memlab` is built without jemalloc, and the laboratory says so. `-DRATOS_JEMALLOC=OFF` does the same anywhere.

To update: change the version and the hash in `CMakeLists.txt`, compare the list of sources with `src/` (`zone.c` is for macOS only), run `configure` with the options above and bring the headers here, `COPYING` too.

`COPYING` is jemalloc's license (BSD, 2 clauses). It goes into every package as `licenses/JEMALLOC-COPYING.txt`.
