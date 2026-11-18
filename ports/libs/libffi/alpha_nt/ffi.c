/* libffi for Windows NT on Alpha, the calling convention of the Microsoft
   compilers:
   - The arguments are a list of 64-bit slots. Slot i < 6 is in a0+i, or in
     f16+i for a float or a double; the slots from the seventh on are in the
     argument area of the caller at 0(sp) and up.
   - An integer of 32 bits or less is sign-extended to 64 bits, also an
     unsigned one (the canonical form of the processor); an 8- or 16-bit
     value is first extended to int by its own type.
   - A float in a register has the register form of the double of the same
     value; in a slot of memory it is the 32-bit value at the start.
   - A structure is passed in its slots (integer registers, then memory).
   - A function returns a structure of 8 bytes or less in v0, a larger one
     through a pointer that the caller gives in slot 0; integers in v0,
     float and double in f0.
   The calls are in ffi.S of this directory. A closure starts with a
   trampoline that loads the closure into t0 ($1) and jumps to
   ffi_closure_NT. */

#include <ffi.h>
#include <ffi_common.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* The slots that ffi_call_NT copies (512 bytes of arguments). */
#define NT_MAX_SLOTS 64
#define NT_REGISTER_SLOTS 6

void ffi_call_NT(void *function, const unsigned long long *slots, unsigned count, const double *fprs,
                 unsigned long long *results);
void ffi_closure_NT(void);
void ffi_closure_helper_NT(ffi_closure *closure, unsigned long long *slots, double *fprs,
                           unsigned long long *result);

static unsigned type_slots(const ffi_type *type) { return (unsigned)(type->size + 7) / 8; }

static int returns_in_memory(const ffi_type *type) {
  return type->type == FFI_TYPE_STRUCT && type->size > 8;
}

static unsigned count_slots(const ffi_cif *cif) {
  unsigned slots = returns_in_memory(cif->rtype) ? 1 : 0, i;
  for (i = 0; i < cif->nargs; ++i)
    slots += type_slots(cif->arg_types[i]);
  return slots;
}

ffi_status ffi_prep_cif_machdep(ffi_cif *cif) {
  unsigned slots = count_slots(cif);
  if (slots > NT_MAX_SLOTS)
    return FFI_BAD_TYPEDEF;
  cif->bytes = slots * 8;
  cif->flags = cif->rtype->type;
  return FFI_OK;
}

/* An integer in its canonical register form. */
static unsigned long long extend(const ffi_type *type, const void *value) {
  switch (type->type) {
  case FFI_TYPE_SINT8: return (unsigned long long)(long long)*(const signed char *)value;
  case FFI_TYPE_UINT8: return *(const unsigned char *)value;
  case FFI_TYPE_SINT16: return (unsigned long long)(long long)*(const short *)value;
  case FFI_TYPE_UINT16: return *(const unsigned short *)value;
  case FFI_TYPE_SINT32:
  case FFI_TYPE_UINT32:
  case FFI_TYPE_INT:
  case FFI_TYPE_POINTER: return (unsigned long long)(long long)*(const int *)value;
  default: return *(const unsigned long long *)value;
  }
}

void ffi_call(ffi_cif *cif, void (*fn)(void), void *rvalue, void **avalue) {
  unsigned long long slots[NT_MAX_SLOTS];
  double fprs[NT_REGISTER_SLOTS] = {0};
  unsigned long long results[2];
  unsigned count = 0, i;
  void *structBuffer = NULL;

  memset(slots, 0, sizeof(slots));
  if (returns_in_memory(cif->rtype)) {
    if (!rvalue)
      rvalue = structBuffer = malloc(cif->rtype->size);
    slots[count++] = (unsigned long long)(long long)(int)(size_t)rvalue;
  }
  for (i = 0; i < cif->nargs; ++i) {
    const ffi_type *type = cif->arg_types[i];
    switch (type->type) {
    case FFI_TYPE_FLOAT:
      if (count < NT_REGISTER_SLOTS)
        fprs[count] = *(const float *)avalue[i];
      else
        memcpy(&slots[count], avalue[i], 4);
      break;
    case FFI_TYPE_DOUBLE:
      if (count < NT_REGISTER_SLOTS)
        fprs[count] = *(const double *)avalue[i];
      memcpy(&slots[count], avalue[i], 8);
      break;
    case FFI_TYPE_STRUCT:
      memcpy(&slots[count], avalue[i], type->size);
      break;
    default:
      slots[count] = extend(type, avalue[i]);
      break;
    }
    count += type_slots(type);
  }

  ffi_call_NT((void *)fn, slots, count, fprs, results);

  if (structBuffer) {
    free(structBuffer);
    return;
  }
  if (!rvalue)
    return;
  switch (cif->flags) {
  case FFI_TYPE_VOID: break;
  case FFI_TYPE_FLOAT: *(float *)rvalue = (float)*(const double *)&results[1]; break;
  case FFI_TYPE_DOUBLE: memcpy(rvalue, &results[1], 8); break;
  case FFI_TYPE_STRUCT:
    if (!returns_in_memory(cif->rtype))
      memcpy(rvalue, results, cif->rtype->size);
    break;
  case FFI_TYPE_SINT8: *(ffi_sarg *)rvalue = (signed char)results[0]; break;
  case FFI_TYPE_UINT8: *(ffi_arg *)rvalue = (unsigned char)results[0]; break;
  case FFI_TYPE_SINT16: *(ffi_sarg *)rvalue = (short)results[0]; break;
  case FFI_TYPE_UINT16: *(ffi_arg *)rvalue = (unsigned short)results[0]; break;
  case FFI_TYPE_UINT32: *(ffi_arg *)rvalue = (unsigned)results[0]; break;
  case FFI_TYPE_SINT32:
  case FFI_TYPE_INT: *(ffi_sarg *)rvalue = (int)results[0]; break;
  default: *(ffi_arg *)rvalue = results[0]; break;
  }
}

/* The closure code of ffi.S saved a0 to a5 in front of the slots of the
   caller (slots), f16 to f21 (fprs); result holds v0 and f0 when it
   returns. */
void ffi_closure_helper_NT(ffi_closure *closure, unsigned long long *slots, double *fprs,
                           unsigned long long *result) {
  ffi_cif *cif = closure->cif;
  void **avalue = alloca(cif->nargs * sizeof(void *));
  float *floats = alloca(cif->nargs * sizeof(float));
  unsigned count = 0, i;
  void *rvalue = result;

  if (returns_in_memory(cif->rtype)) {
    rvalue = (void *)(size_t)slots[count++];
    result[0] = slots[0];
  }
  for (i = 0; i < cif->nargs; ++i) {
    const ffi_type *type = cif->arg_types[i];
    if (type->type == FFI_TYPE_FLOAT && count < NT_REGISTER_SLOTS) {
      floats[i] = (float)fprs[count];
      avalue[i] = &floats[i];
    } else if (type->type == FFI_TYPE_DOUBLE && count < NT_REGISTER_SLOTS) {
      avalue[i] = &fprs[count];
    } else {
      /* Little endian: the value is at the start of its slot. */
      avalue[i] = &slots[count];
    }
    count += type_slots(type);
  }

  closure->fun(cif, rvalue, avalue, closure->user_data);

  switch (cif->rtype->type) {
  case FFI_TYPE_FLOAT: {
    double value = *(float *)result;
    memcpy(&result[1], &value, 8);
    break;
  }
  case FFI_TYPE_DOUBLE: result[1] = result[0]; break;
  /* v0 in the canonical form of the type. */
  case FFI_TYPE_SINT8: result[0] = (unsigned long long)(long long)(signed char)result[0]; break;
  case FFI_TYPE_UINT8: result[0] = (unsigned char)result[0]; break;
  case FFI_TYPE_SINT16: result[0] = (unsigned long long)(long long)(short)result[0]; break;
  case FFI_TYPE_UINT16: result[0] = (unsigned short)result[0]; break;
  case FFI_TYPE_SINT32:
  case FFI_TYPE_UINT32:
  case FFI_TYPE_INT:
  case FFI_TYPE_POINTER: result[0] = (unsigned long long)(long long)(int)result[0]; break;
  default: break;
  }
}

/* The trampoline at the start of a closure:
     br   $1,0          $1 = the address of the next instruction
     ldl  $27,12($1)    the code (ffi_closure_NT)
     ldl  $1,16($1)     the closure
     jmp  $31,($27),0
     .long ffi_closure_NT, closure
   Windows NT for Alpha runs code from the heap; the instruction cache is
   flushed after the trampoline is written. */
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
  unsigned *tramp = (unsigned *)closure->tramp;
  if (cif->abi != FFI_NT)
    return FFI_BAD_ABI;
  tramp[0] = 0xC0200000; /* br   $1,0 */
  tramp[1] = 0xA361000C; /* ldl  $27,12($1) */
  tramp[2] = 0xA0210010; /* ldl  $1,16($1) */
  tramp[3] = 0x6BFB0000; /* jmp  $31,($27),0 */
  tramp[4] = (unsigned)(size_t)ffi_closure_NT;
  tramp[5] = (unsigned)(size_t)codeloc;
  closure->cif = cif;
  closure->fun = fun;
  closure->user_data = user_data;
  FlushInstructionCache(GetCurrentProcess(), tramp, FFI_TRAMPOLINE_SIZE);
  return FFI_OK;
}
