/* Included before each file of nginx and of its configuration tests.
   nginx has a 64-bit off_t on Windows (ngx_win32_config.h); the run-time
   library declares no off_t for it (_CRT_DECLARE_NONSTDC_NAMES=0), and
   this one is the same for the tests of the libraries, whose headers use
   off_t (OpenSSL). */
typedef __int64 off_t;
