# Generic: the sample application of the Microsoft SDK

"Generic" is the sample of the Windows NT 3.1 SDK with a window class, a
menu, accelerators and an About dialog that reads its own version
resource. Its sources are a part of the Microsoft SDK and are not in
this repository: the build takes them from `MSTOOLS/samples/generic`.

```
cmake -G Ninja -S . -B build -DNT31_MSTOOLS_DIR=<MSTOOLS of the SDK> \
  -DCMAKE_TOOLCHAIN_FILE=<prefix>/share/nt31/cmake/nt31-i686.cmake
cmake --build build
```

The C source is used as it is. `adapt.cmake` writes changed copies of the
resource files into the build directory, because `llvm-rc` does not
accept all that the resource compiler of 1993 did:

- `RCINCLUDE generic.dlg` and `RCINCLUDE generic.rcv` become `#include`.
- `Generic.ICO` becomes `generic.ico` (file names on the build host are
  case-sensitive).
- Two `MENUITEM` lines of the popup `&Edit` get the comma ahead of their
  identifier.
- The accelerators `"?", IDM_ABOUT, ALT` and `"/", IDM_ABOUT, ALT` are
  removed: `llvm-rc` permits `ALT` only for `VIRTKEY` accelerators.
- `\251` (©) and `\256` (®) become `(C)` and `(R)`: `llvm-rc` rejects
  such bytes in strings that are not Unicode.
