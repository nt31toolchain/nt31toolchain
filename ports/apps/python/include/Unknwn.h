/* The COM part of CPython's _ctypes module: the headers of winapi/ (in C,
   with the small first letter of the SDK), and the BSTR functions and
   IErrorInfo of OLE Automation. On Windows NT 3.1 without ole32.dll and
   oleaut32.dll they work without the system (see winapi/api/ole.txt). */
#include <objbase.h>
#include <oaidl.h>
#include <oleauto.h>
