#ifndef NT31_INTTYPES_H
#define NT31_INTTYPES_H
/* The SDK has no <inttypes.h>. The 64-bit conversions are for the C99
   snprintf of this directory (nt31_printf.c); printf and scanf of the SDK
   C runtime do not know a 64-bit length modifier. */

#include <stddef.h>
#include <stdint.h>

#define PRId8 "d"
#define PRIi8 "i"
#define PRIo8 "o"
#define PRIu8 "u"
#define PRIx8 "x"
#define PRIX8 "X"
#define PRId16 "d"
#define PRIi16 "i"
#define PRIo16 "o"
#define PRIu16 "u"
#define PRIx16 "x"
#define PRIX16 "X"
#define PRId32 "d"
#define PRIi32 "i"
#define PRIo32 "o"
#define PRIu32 "u"
#define PRIx32 "x"
#define PRIX32 "X"
#define PRId64 "lld"
#define PRIi64 "lli"
#define PRIo64 "llo"
#define PRIu64 "llu"
#define PRIx64 "llx"
#define PRIX64 "llX"
#define PRIdPTR "d"
#define PRIiPTR "i"
#define PRIoPTR "o"
#define PRIuPTR "u"
#define PRIxPTR "x"
#define PRIXPTR "X"
#define PRIdMAX PRId64
#define PRIiMAX PRIi64
#define PRIoMAX PRIo64
#define PRIuMAX PRIu64
#define PRIxMAX PRIx64
#define PRIXMAX PRIX64
#define PRIdLEAST8 PRId8
#define PRIiLEAST8 PRIi8
#define PRIoLEAST8 PRIo8
#define PRIuLEAST8 PRIu8
#define PRIxLEAST8 PRIx8
#define PRIXLEAST8 PRIX8
#define PRIdLEAST16 PRId16
#define PRIiLEAST16 PRIi16
#define PRIoLEAST16 PRIo16
#define PRIuLEAST16 PRIu16
#define PRIxLEAST16 PRIx16
#define PRIXLEAST16 PRIX16
#define PRIdLEAST32 PRId32
#define PRIiLEAST32 PRIi32
#define PRIoLEAST32 PRIo32
#define PRIuLEAST32 PRIu32
#define PRIxLEAST32 PRIx32
#define PRIXLEAST32 PRIX32
#define PRIdLEAST64 PRId64
#define PRIiLEAST64 PRIi64
#define PRIoLEAST64 PRIo64
#define PRIuLEAST64 PRIu64
#define PRIxLEAST64 PRIx64
#define PRIXLEAST64 PRIX64
#define PRIdFAST8 PRId8
#define PRIiFAST8 PRIi8
#define PRIoFAST8 PRIo8
#define PRIuFAST8 PRIu8
#define PRIxFAST8 PRIx8
#define PRIXFAST8 PRIX8
#define PRIdFAST16 PRId16
#define PRIiFAST16 PRIi16
#define PRIoFAST16 PRIo16
#define PRIuFAST16 PRIu16
#define PRIxFAST16 PRIx16
#define PRIXFAST16 PRIX16
#define PRIdFAST32 PRId32
#define PRIiFAST32 PRIi32
#define PRIoFAST32 PRIo32
#define PRIuFAST32 PRIu32
#define PRIxFAST32 PRIx32
#define PRIXFAST32 PRIX32
#define PRIdFAST64 PRId64
#define PRIiFAST64 PRIi64
#define PRIoFAST64 PRIo64
#define PRIuFAST64 PRIu64
#define PRIxFAST64 PRIx64
#define PRIXFAST64 PRIX64

#define SCNd32 "d"
#define SCNi32 "i"
#define SCNo32 "o"
#define SCNu32 "u"
#define SCNx32 "x"
/* 8-bit and 64-bit numbers: scanf of the run-time library reads such
   formats (nt31_scanf.c); that of the SDK C runtime cannot. */
#define SCNd8 "hhd"
#define SCNdLEAST8 SCNd8
#define SCNdFAST8 SCNd8
#define SCNd64 "lld"
#define SCNdLEAST64 SCNd64
#define SCNdFAST64 SCNd64
#define SCNdMAX SCNd64
#define SCNi8 "hhi"
#define SCNiLEAST8 SCNi8
#define SCNiFAST8 SCNi8
#define SCNi64 "lli"
#define SCNiLEAST64 SCNi64
#define SCNiFAST64 SCNi64
#define SCNiMAX SCNi64
#define SCNo8 "hho"
#define SCNoLEAST8 SCNo8
#define SCNoFAST8 SCNo8
#define SCNo64 "llo"
#define SCNoLEAST64 SCNo64
#define SCNoFAST64 SCNo64
#define SCNoMAX SCNo64
#define SCNu8 "hhu"
#define SCNuLEAST8 SCNu8
#define SCNuFAST8 SCNu8
#define SCNu64 "llu"
#define SCNuLEAST64 SCNu64
#define SCNuFAST64 SCNu64
#define SCNuMAX SCNu64
#define SCNx8 "hhx"
#define SCNxLEAST8 SCNx8
#define SCNxFAST8 SCNx8
#define SCNx64 "llx"
#define SCNxLEAST64 SCNx64
#define SCNxFAST64 SCNx64
#define SCNxMAX SCNx64
#define SCNd16 "hd"
#define SCNdLEAST16 SCNd16
#define SCNdLEAST32 SCNd32
#define SCNdFAST16 SCNd16
#define SCNdFAST32 SCNd32
#define SCNdPTR SCNd32
#define SCNi16 "hi"
#define SCNiLEAST16 SCNi16
#define SCNiLEAST32 SCNi32
#define SCNiFAST16 SCNi16
#define SCNiFAST32 SCNi32
#define SCNiPTR SCNi32
#define SCNo16 "ho"
#define SCNoLEAST16 SCNo16
#define SCNoLEAST32 SCNo32
#define SCNoFAST16 SCNo16
#define SCNoFAST32 SCNo32
#define SCNoPTR SCNo32
#define SCNu16 "hu"
#define SCNuLEAST16 SCNu16
#define SCNuLEAST32 SCNu32
#define SCNuFAST16 SCNu16
#define SCNuFAST32 SCNu32
#define SCNuPTR SCNu32
#define SCNx16 "hx"
#define SCNxLEAST16 SCNx16
#define SCNxLEAST32 SCNx32
#define SCNxFAST16 SCNx16
#define SCNxFAST32 SCNx32
#define SCNxPTR SCNx32

#ifdef __cplusplus
extern "C" {
#endif
long long strtoll(const char *nptr, char **endptr, int base);
unsigned long long strtoull(const char *nptr, char **endptr, int base);
long long wcstoll(const wchar_t *nptr, wchar_t **endptr, int base);
unsigned long long wcstoull(const wchar_t *nptr, wchar_t **endptr, int base);
#ifdef __cplusplus
}
#endif

typedef struct {
    intmax_t quot;
    intmax_t rem;
} imaxdiv_t;

static __inline imaxdiv_t imaxdiv(intmax_t numerator, intmax_t denominator) {
    imaxdiv_t result;
    result.quot = numerator / denominator;
    result.rem = numerator % denominator;
    return result;
}
static __inline intmax_t wcstoimax(const wchar_t *nptr, wchar_t **endptr, int base) {
    return wcstoll(nptr, endptr, base);
}
static __inline uintmax_t wcstoumax(const wchar_t *nptr, wchar_t **endptr, int base) {
    return wcstoull(nptr, endptr, base);
}

static __inline intmax_t imaxabs(intmax_t value) { return value < 0 ? -value : value; }
static __inline intmax_t strtoimax(const char *nptr, char **endptr, int base) {
    return strtoll(nptr, endptr, base);
}
static __inline uintmax_t strtoumax(const char *nptr, char **endptr, int base) {
    return strtoull(nptr, endptr, base);
}

#endif
