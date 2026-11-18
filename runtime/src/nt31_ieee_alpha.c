/* Software completion of IEEE floating-point exceptions on Windows NT 3.1
   for Alpha, which stops a program also at a masked exception. Code built
   with -mieee has a trapb after each operation that can trap. The system
   reports the address of the instruction before that operation; the
   filter finds the operation, computes its IEEE result with the integer
   arithmetic of compiler-rt and continues after the trapb. Later versions
   of Windows NT do this themselves. */

#if defined(_M_ALPHA)

#include <windows.h>
#include <string.h>

double __adddf3(double, double);
double __subdf3(double, double);
double __muldf3(double, double);
double __divdf3(double, double);
float __addsf3(float, float);
float __subsf3(float, float);
float __mulsf3(float, float);
float __divsf3(float, float);
int __unorddf2(double, double);
int __eqdf2(double, double);
int __ltdf2(double, double);
int __ledf2(double, double);
float __truncdfsf2(double);
double __extendsfdf2(float);
double __floatdidf(long long);
float __floatdisf(long long);

extern IMAGE_DOS_HEADER __ImageBase;

#define IS_TRAPB(word) (((word) & 0xFC00FFFFu) == 0x60000000u)
#define IS_FP_OPERATE(word) (((word) >> 26) == 0x16)
#define CMPT_TRUE 0x4000000000000000ull
#define CVTST 0x2AC

static LPTOP_LEVEL_EXCEPTION_FILTER next_filter;

static double as_double(ULONGLONG bits) {
    double d;
    memcpy(&d, &bits, sizeof(d));
    return d;
}

static ULONGLONG as_bits(double d) {
    ULONGLONG bits;
    memcpy(&bits, &d, sizeof(bits));
    return bits;
}

/* A single in a register has the format that LDS makes: the exponent
   widened to 11 bits (0 and all ones stay), the fraction at the top. */
static float single_operand(ULONGLONG bits) {
    DWORD word = (DWORD)((bits >> 32) & 0xC0000000u) | (DWORD)((bits >> 29) & 0x3FFFFFFFu);
    float f;
    memcpy(&f, &word, sizeof(f));
    return f;
}

static ULONGLONG single_result(float f) {
    DWORD word;
    ULONGLONG exponent;
    memcpy(&word, &f, sizeof(word));
    exponent = (word >> 23) & 0xFF;
    if (exponent == 0xFF)
        exponent = 0x7FF;
    else if (exponent != 0)
        exponent += 1023 - 127;
    return (ULONGLONG)(word >> 31) << 63 | exponent << 52 | (ULONGLONG)(word & 0x7FFFFF) << 29;
}

/* CVTTQ: chopped or rounded to nearest; Alpha gives 0 for a NaN or an
   infinity, and the low 64 bits of a result that is too large. */
static ULONGLONG to_integer(ULONGLONG bits, int nearest) {
    unsigned exponent = (unsigned)(bits >> 52) & 0x7FF;
    ULONGLONG mantissa = (bits & 0xFFFFFFFFFFFFFull) | (1ull << 52), result;
    int shift = (int)exponent - 1075;

    if (exponent == 0x7FF || exponent == 0)
        return 0;
    if (shift >= 0) {
        result = shift < 64 ? mantissa << shift : 0;
    } else if (shift <= -64) {
        result = 0;
    } else {
        ULONGLONG rest = mantissa & ((1ull << -shift) - 1), half = 1ull << (-shift - 1);
        result = mantissa >> -shift;
        if (nearest && (rest > half || (rest == half && (result & 1))))
            ++result;
    }
    return (bits >> 63) ? (ULONGLONG)(0 - result) : result;
}

/* The status bit of each exception in the software FPCR of the system,
   which is in the TEB (offset 200) and which _statusfp reads. */
static const struct {
    DWORD code;
    DWORD bit;
} STATUS_BITS[] = {
    {STATUS_FLOAT_INVALID_OPERATION, 0x20000}, {STATUS_FLOAT_DENORMAL_OPERAND, 0x20000},
    {STATUS_FLOAT_DIVIDE_BY_ZERO, 0x40000},    {STATUS_FLOAT_OVERFLOW, 0x80000},
    {STATUS_FLOAT_UNDERFLOW, 0x100000},        {STATUS_FLOAT_INEXACT_RESULT, 0x200000},
};

static volatile DWORD *software_fpcr(void) {
    char *teb;
    __asm__ volatile("call_pal 0xab\n\tbis $0,$0,%0" : "=r"(teb) : : "$0");
    return (volatile DWORD *)(teb + 200);
}

static BOOL complete(EXCEPTION_RECORD *record, CONTEXT *context) {
    ULONGLONG *f = &context->FltF0;
    DWORD *at = (DWORD *)(ULONG_PTR)context->Fir, word = 0;
    DWORD *resume = NULL;
    unsigned fa, fb, fc, function;
    static const int nearest[] = {1, 0, 2, -1};
    int i, status = -1;
    ULONGLONG a, b, r;

    for (i = 0; i < (int)(sizeof(STATUS_BITS) / sizeof(STATUS_BITS[0])); ++i)
        if (STATUS_BITS[i].code == record->ExceptionCode)
            status = i;
    if (status < 0)
        return FALSE;
    for (i = 0; i < 4 && !resume; ++i) {
        if (IS_FP_OPERATE(at[nearest[i]]) && IS_TRAPB(at[nearest[i] + 1])) {
            word = at[nearest[i]];
            resume = at + nearest[i] + 2;
        }
    }
    if (!resume)
        return FALSE;
    fa = (word >> 21) & 31;
    fb = (word >> 16) & 31;
    function = (word >> 5) & 0x7FF;
    fc = word & 31;
    a = fa == 31 ? 0 : f[fa];
    b = fb == 31 ? 0 : f[fb];

    switch ((function & 0x3FF) == CVTST ? CVTST : function & 0x3F) {
    case 0x00: r = single_result(__addsf3(single_operand(a), single_operand(b))); break;
    case 0x01: r = single_result(__subsf3(single_operand(a), single_operand(b))); break;
    case 0x02: r = single_result(__mulsf3(single_operand(a), single_operand(b))); break;
    case 0x03: r = single_result(__divsf3(single_operand(a), single_operand(b))); break;
    case 0x20: r = as_bits(__adddf3(as_double(a), as_double(b))); break;
    case 0x21: r = as_bits(__subdf3(as_double(a), as_double(b))); break;
    case 0x22: r = as_bits(__muldf3(as_double(a), as_double(b))); break;
    case 0x23: r = as_bits(__divdf3(as_double(a), as_double(b))); break;
    case 0x24: r = __unorddf2(as_double(a), as_double(b)) ? CMPT_TRUE : 0; break;
    case 0x25:
        r = !__unorddf2(as_double(a), as_double(b)) && __eqdf2(as_double(a), as_double(b)) == 0 ? CMPT_TRUE : 0;
        break;
    case 0x26:
        r = !__unorddf2(as_double(a), as_double(b)) && __ltdf2(as_double(a), as_double(b)) < 0 ? CMPT_TRUE : 0;
        break;
    case 0x27:
        r = !__unorddf2(as_double(a), as_double(b)) && __ledf2(as_double(a), as_double(b)) <= 0 ? CMPT_TRUE : 0;
        break;
    case 0x2C: r = single_result(__truncdfsf2(as_double(b))); break;
    case CVTST: r = as_bits(__extendsfdf2(single_operand(b))); break;
    case 0x2F: r = to_integer(b, ((function >> 6) & 3) != 0); break;
    case 0x3C: r = single_result(__floatdisf((long long)b)); break;
    case 0x3E: r = as_bits(__floatdidf((long long)b)); break;
    default:
        return FALSE;
    }
    if (fc != 31)
        f[fc] = r;
    *software_fpcr() |= STATUS_BITS[status].bit;
    context->Fir = (ULONGLONG)(LONGLONG)(LONG)(ULONG_PTR)resume;
    return TRUE;
}

static LONG WINAPI completion_filter(EXCEPTION_POINTERS *pointers) {
    if (complete(pointers->ExceptionRecord, pointers->ContextRecord))
        return EXCEPTION_CONTINUE_EXECUTION;
    return next_filter ? next_filter(pointers) : EXCEPTION_CONTINUE_SEARCH;
}

/* Only the program installs the filter: a DLL can be unloaded. */
static void install(void) {
    if ((HMODULE)&__ImageBase == GetModuleHandleA(NULL))
        next_filter = SetUnhandledExceptionFilter(completion_filter);
}

#pragma section(".CRT$XCU", read)
__declspec(allocate(".CRT$XCU")) void(__cdecl *__nt31_ieee_completion)(void) = install;

#endif
