/* libffi for Windows NT on PowerPC (little endian), the calling convention
   of the Microsoft compilers:
   - The arguments are a list of words. The first eight are in r3 to r10,
     the others in the parameter area of the caller at 24(r1) and up; the
     words of the registers have their place there too.
   - A double, a 64-bit integer and a structure of 8 bytes or more start at
     an even word; a 64-bit integer has its low word first.
   - float and double arguments are also in f1 to f13, in their order; a
     float takes one word.
   - Structures are passed in their words, also those with floating-point
     members.
   - A function returns a structure through a pointer that the caller gives
     as a hidden first argument; integers in r3 (64 bits: r3 low, r4 high),
     float and double in f1.
   - A function pointer is the address of a descriptor {code, TOC}.
   The calls are in ffi.S of this directory. A closure is a descriptor whose
   TOC word is the closure: its code takes the closure from r2. */

#include <ffi.h>
#include <ffi_common.h>
#include <stdlib.h>
#include <string.h>

/* The words of the parameter area that ffi_call_NT gives (512 bytes). */
#define NT_MAX_WORDS 128
#define NT_FPRS 13

void ffi_call_NT(void *function, const unsigned *words, unsigned count, const double *fprs, unsigned *results);
void ffi_closure_helper_NT(ffi_closure *closure, unsigned *words, double *fprs, unsigned *result);
extern const char ffi_closure_NT_code[];

static unsigned type_words(const ffi_type *type) { return (unsigned)(type->size + 3) / 4; }

static int is_even_aligned(const ffi_type *type) {
  switch (type->type) {
  case FFI_TYPE_DOUBLE:
  case FFI_TYPE_SINT64:
  case FFI_TYPE_UINT64:
    return 1;
  case FFI_TYPE_STRUCT:
    return type->size >= 8;
  default:
    return 0;
  }
}

static unsigned count_words(ffi_cif *cif, unsigned nargs) {
  unsigned words = cif->rtype->type == FFI_TYPE_STRUCT ? 1 : 0, i;
  for (i = 0; i < nargs; ++i) {
    if (is_even_aligned(cif->arg_types[i]))
      words += words & 1;
    words += type_words(cif->arg_types[i]);
  }
  return words;
}

ffi_status ffi_prep_cif_machdep(ffi_cif *cif) {
  unsigned words = count_words(cif, cif->nargs);
  if (words > NT_MAX_WORDS)
    return FFI_BAD_TYPEDEF;
  cif->bytes = words * 4;
  cif->flags = cif->rtype->type;
  return FFI_OK;
}

static void store_value(unsigned *word, const ffi_type *type, const void *value) {
  switch (type->type) {
  case FFI_TYPE_SINT8: *word = (unsigned)(int)*(const signed char *)value; break;
  case FFI_TYPE_UINT8: *word = *(const unsigned char *)value; break;
  case FFI_TYPE_SINT16: *word = (unsigned)(int)*(const short *)value; break;
  case FFI_TYPE_UINT16: *word = *(const unsigned short *)value; break;
  default: memcpy(word, value, type->size); break;
  }
}

void ffi_call(ffi_cif *cif, void (*fn)(void), void *rvalue, void **avalue) {
  unsigned words[NT_MAX_WORDS];
  double fprs[NT_FPRS] = {0};
  unsigned results[4];
  unsigned count = 0, nfprs = 0, i;
  int structReturn = cif->rtype->type == FFI_TYPE_STRUCT;
  void *structBuffer = NULL;

  memset(words, 0, sizeof(words));
  if (structReturn) {
    if (!rvalue)
      rvalue = structBuffer = malloc(cif->rtype->size ? cif->rtype->size : 1);
    words[count++] = (unsigned)(size_t)rvalue;
  }
  for (i = 0; i < cif->nargs; ++i) {
    const ffi_type *type = cif->arg_types[i];
    if (is_even_aligned(type))
      count += count & 1;
    if (type->type == FFI_TYPE_FLOAT && nfprs < NT_FPRS)
      fprs[nfprs++] = *(const float *)avalue[i];
    else if (type->type == FFI_TYPE_DOUBLE && nfprs < NT_FPRS)
      fprs[nfprs++] = *(const double *)avalue[i];
    store_value(&words[count], type, avalue[i]);
    count += type_words(type);
  }

  ffi_call_NT((void *)fn, words, count, fprs, results);

  if (structReturn) {
    free(structBuffer);
    return;
  }
  if (!rvalue)
    return;
  switch (cif->flags) {
  case FFI_TYPE_VOID: break;
  case FFI_TYPE_FLOAT: *(float *)rvalue = (float)*(double *)&results[2]; break;
  case FFI_TYPE_DOUBLE: memcpy(rvalue, &results[2], 8); break;
  case FFI_TYPE_SINT64:
  case FFI_TYPE_UINT64: memcpy(rvalue, results, 8); break;
  default: *(ffi_arg *)rvalue = results[0]; break;
  }
}

/* The closure code of ffi.S saved r3 to r10 in the parameter area of the
   caller (words) and f1 to f13 (fprs); result holds r3, r4 and f1 when it
   returns. */
void ffi_closure_helper_NT(ffi_closure *closure, unsigned *words, double *fprs, unsigned *result) {
  ffi_cif *cif = closure->cif;
  void **avalue = alloca(cif->nargs * sizeof(void *));
  float *floats = alloca(cif->nargs * sizeof(float));
  unsigned count = 0, nfprs = 0, i;
  void *rvalue = result;

  if (cif->rtype->type == FFI_TYPE_STRUCT) {
    rvalue = (void *)(size_t)words[count++];
    result[0] = (unsigned)(size_t)rvalue;
  }
  for (i = 0; i < cif->nargs; ++i) {
    const ffi_type *type = cif->arg_types[i];
    if (is_even_aligned(type))
      count += count & 1;
    if (type->type == FFI_TYPE_FLOAT && nfprs < NT_FPRS) {
      floats[i] = (float)fprs[nfprs++];
      avalue[i] = &floats[i];
    } else if (type->type == FFI_TYPE_DOUBLE && nfprs < NT_FPRS) {
      avalue[i] = &fprs[nfprs++];
    } else {
      avalue[i] = &words[count];
    }
    count += type_words(type);
  }

  closure->fun(cif, rvalue, avalue, closure->user_data);

  if (cif->rtype->type == FFI_TYPE_FLOAT) {
    double value = *(float *)result;
    memcpy(&result[2], &value, 8);
  } else if (cif->rtype->type == FFI_TYPE_DOUBLE) {
    memcpy(&result[2], result, 8);
  }
}

/* A closure's tramp[] is its descriptor, and the code it points to
   (ffi_closure_NT_code) is shared by every closure: nothing is generated
   at run time, unlike the other libffi backends' closures.c, so a plain
   malloc is enough. (closure and code are the same address: the
   descriptor itself is what calling code uses as the function pointer.) */
void *ffi_closure_alloc(size_t size, void **code) {
  void *p = malloc(size);
  if (code)
    *code = p;
  return p;
}

void ffi_closure_free(void *closure) {
  free(closure);
}

ffi_status ffi_prep_closure_loc(ffi_closure *closure, ffi_cif *cif,
                                void (*fun)(ffi_cif *, void *, void **, void *), void *user_data,
                                void *codeloc) {
  void **descriptor = (void **)closure->tramp;
  if (cif->abi != FFI_NT)
    return FFI_BAD_ABI;
  (void)codeloc;
  descriptor[0] = (void *)ffi_closure_NT_code;
  descriptor[1] = closure;
  /* The TOC pointer of this image: the second word of a descriptor. */
  descriptor[2] = ((void **)(void *)ffi_closure_helper_NT)[1];
  closure->cif = cif;
  closure->fun = fun;
  closure->user_data = user_data;
  return FFI_OK;
}
