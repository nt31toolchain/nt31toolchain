# NT 3.1 Toolchain

Extracts the headers and import libraries from the Windows NT 3.1 SDK
(`mstools/`) and converts the libraries into a form current `clang`/`lld`
can read, so NT 3.1-era Win32 programs can be built with a modern
toolchain.

## Build

```
docker build -t nt31_toolchain .
```

The build:

1. Installs `clang`, `llvm`, `lld`, and `python3`.
2. Runs `convert_libs.sh`, which converts every `.lib` file under
   `mstools/lib/<arch>/` into `mstools/newlib/<arch>/` inside the image.
3. Compiles and links `foo.c` (a minimal `MessageBoxA` program) against
   the converted i386 libraries as a smoke test. The build fails if this
   does not produce a valid PE executable. This is a **link-only**
   check — it does not execute the result under Wine or Windows.

## Why conversion is needed

The original SDK `.lib` files are COFF archives from 1993-era Microsoft
tools, and three things make them unusable as-is with `llvm-ar`/`lld-link`.

Genuine compiled code (e.g. `crtdll.lib`'s CRT startup objects) hits
two low-level encoding problems:

- Every archive member in a given import library (one member per
  exported function) shares the identical stored name (e.g. every
  member of `kernel32.lib` is named `obj/i386/kernel32.def`). Extracting
  by name, as a naive `ar x` does, collapses all same-named members
  into one file and silently discards the rest — an import library
  with over a thousand exports is reduced to a single, arbitrary
  symbol.
- Individual object members store section and relocation offsets as
  one running byte count across the whole object, instead of per
  section, and every code section declares `IMAGE_SCN_CNT_CODE` but
  not `IMAGE_SCN_MEM_EXECUTE`/`_READ`. Modern `llvm`/`lld` require
  section-relative offsets and take the declared permission flags at
  face value (producing a section with no execute permission at all),
  where the era's linker applied sensible defaults regardless.
  `ar_split.py` extracts every archive member by position (never by
  name, so nothing is lost) and byte-patches both of these for any
  member it keeps as a real object.

The DLL import plumbing itself — one "head" descriptor object per
DLL, a null-terminator pair, and a `jmp [__imp_X]` call-thunk plus a
data-pointer object per imported function — is a deeper problem: it
uses the classic `.idata$2`–`.idata$6` raw-section scheme without any
COMDAT annotation, which `lld-link`'s merge logic (built for that
scheme's modern, COMDAT-annotated form) cannot correctly attribute
per DLL once thousands of these are pulled into one link. Verified
with `objdump`: two different imported DLLs ended up with
byte-identical `FirstThunk`/`OriginalFirstThunk` RVAs, and even a
single-DLL, single-function program still jumped to an unbound-looking
address and crashed the instant it called through such a thunk
(confirmed under Wine 10.0: "Unhandled page fault on execute access").
`ar_split.py` discards every member belonging to this scheme entirely
and instead collects the plain list of function names each DLL
provided, then regenerates a single, standard import library for that
DLL with `llvm-dlltool` (`-k`, to make the runtime lookup name match
the DLL's real undecorated export name while keeping the `@N`-decorated
symbol old-style, non-`dllimport` code links against). `convert_libs.sh`
repacks the result — kept objects plus regenerated import libraries —
into one new archive per library with `llvm-ar`.

## Architectures

`convert_libs.sh` converts every architecture present under
`mstools/lib/` (currently `i386` and `mips`) — extraction does not
depend on whether clang can actually target that architecture.

Only **i386** is currently buildable: clang does not yet have MIPS
support for Windows (its MIPS backend only emits ELF object files, not
the COFF format these libraries use), so the converted `mips` libraries
cannot be linked with clang/lld today, even though they convert
cleanly.

## Building a program

```
clang -target i386-pc-windows-msvc -fuse-ld=lld -c yourprogram.c \
    -I mstools/h -o yourprogram.obj

clang -target i386-pc-windows-msvc -fuse-ld=lld yourprogram.obj \
    -o yourprogram.exe \
    -L mstools/newlib/i386 -l<library...> -nostdlib \
    -Wl,-entry:<EntryPointSymbol> -Wl,-subsystem:windows \
    -Wl,/safeseh:no
```

`/safeseh:no` is required because the converted objects predate SEH
tables and carry no `@feat.00` flag.


## Layout

| Path | Contents |
| --- | --- |
| `mstools/` | Original, unmodified NT 3.1 SDK payload (headers, libraries, tools, docs). |
| `convert_libs.sh` | Converts every `mstools/lib/<arch>/*.lib` into `mstools/newlib/<arch>/*.lib`. |
| `ar_split.py` | Archive-splitting and COFF-object-fixing logic used by `convert_libs.sh`. |
| `foo.c` | Minimal Win32 program used as a build smoke test. |
| `Dockerfile` | Reproducible build environment; runs the conversion and smoke test. |
| `examples/generic/` | Sources for the Generic sample (window, menu, About dialog). |
| `generic.exe` | Prebuilt Generic sample binary. |

## Known limitations

- Converted libraries are not copied out of the image; extract them
  with `docker cp` from a container, or add a bind mount.
- MIPS libraries convert but cannot be linked (see Architectures above).
- `ar_split.py` decorates every regenerated import name the same way
  (strip `__imp_`, strip one leading underscore, pass `-k` to
  `llvm-dlltool`), which is correct for the overwhelming majority of
  `@N`-decorated `__stdcall` Win32 API exports. A handful of `cdecl`
  CRT-internal symbols (e.g. `_mcount`, `_penter`, and C++-mangled
  names in `crtdll.lib`) may end up with a lookup name that doesn't
  exactly match the real DLL export; none of these are used by
  `foo.c` or the Generic example. Not expected to affect normal Win32
  API usage.
