#ifndef NT31_WINAPIFAMILY_H
#define NT31_WINAPIFAMILY_H
/* This SDK predates the UWP/desktop API-family partitioning scheme;
   everything built here is a plain desktop app. */
#define WINAPI_PARTITION_DESKTOP 1
#define WINAPI_FAMILY_PARTITION(x) (x)
#endif
