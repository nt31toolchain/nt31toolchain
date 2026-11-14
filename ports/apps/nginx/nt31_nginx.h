/* Included before each nginx file and configuration test: nginx has its own
   64-bit off_t on Windows (ngx_win32_config.h), the run-time library declares
   none (_CRT_DECLARE_NONSTDC_NAMES=0), and the OpenSSL headers of the library
   tests use off_t. */
typedef __int64 off_t;
