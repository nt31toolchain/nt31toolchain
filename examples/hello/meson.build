# Hello world in C and C++ and with a window, for the NT 3.1 SDK toolchain:
#   meson setup --cross-file <prefix>/share/nt31/meson/nt31-mips.ini build
#   ninja -C build
project('hello', 'c', 'cpp')
executable('hello_c', 'hello.c')
executable('hello_cxx', 'hello.cpp')
executable('hello_gui', 'hello_gui.c', win_subsystem: 'windows',
           dependencies: meson.get_compiler('c').find_library('user32'))
