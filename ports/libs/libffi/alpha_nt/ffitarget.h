/* libffi target of Windows NT for Alpha: the calling convention of the
   Microsoft compilers. See ffi.c in this directory.
   The frame of the file follows the ffitarget.h files of libffi
   (Copyright (c) 1996-2024 Anthony Green, Red Hat, Inc and others; MIT
   licence, see src/LICENSE). */
#ifndef LIBFFI_TARGET_H
#define LIBFFI_TARGET_H

#ifndef LIBFFI_H
#error "Please do not include ffitarget.h directly into your source.  Use ffi.h instead."
#endif

#ifndef LIBFFI_ASM
/* The registers are 64 bits wide; a return value fills one. */
typedef unsigned long long ffi_arg;
typedef signed long long ffi_sarg;

typedef enum ffi_abi {
  FFI_FIRST_ABI = 0,
  FFI_NT,
  FFI_LAST_ABI,
  FFI_DEFAULT_ABI = FFI_NT
} ffi_abi;
#endif

/* A closure starts with a trampoline of four instructions and two words
   (ffi.c). */
#define FFI_CLOSURES 1
#define FFI_GO_CLOSURES 0
#define FFI_TRAMPOLINE_SIZE 24
#define FFI_NATIVE_RAW_API 0

#endif
