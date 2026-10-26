/*
 * Entry point of python.exe for Windows NT 3.x.
 *
 * The C runtime of 1993 has no wmain: the arguments come in the ANSI code
 * page. In the static build, the modules that the standard Windows build
 * has as separate DLLs are part of this program and are registered here.
 * In the shared build (NT31_PYTHON_SHARED) they are extension modules.
 *
 */
#include "Python.h"

#ifndef NT31_PYTHON_SHARED
extern PyObject *PyInit__socket(void);
extern PyObject *PyInit_select(void);
extern PyObject *PyInit_unicodedata(void);
extern PyObject *PyInit__queue(void);
extern PyObject *PyInit_pyexpat(void);
#ifdef NT31_PYTHON_FFI
extern PyObject *PyInit__ctypes(void);
#endif
#ifdef NT31_PYTHON_OPENSSL
extern PyObject *PyInit__ssl(void);
extern PyObject *PyInit__hashlib(void);
#endif

#endif

int main(int argc, char **argv)
{
#ifndef NT31_PYTHON_SHARED
    PyImport_AppendInittab("_socket", PyInit__socket);
    PyImport_AppendInittab("select", PyInit_select);
    PyImport_AppendInittab("unicodedata", PyInit_unicodedata);
    PyImport_AppendInittab("_queue", PyInit__queue);
    PyImport_AppendInittab("pyexpat", PyInit_pyexpat);
#ifdef NT31_PYTHON_FFI
    PyImport_AppendInittab("_ctypes", PyInit__ctypes);
#endif
#ifdef NT31_PYTHON_OPENSSL
    PyImport_AppendInittab("_ssl", PyInit__ssl);
    PyImport_AppendInittab("_hashlib", PyInit__hashlib);
#endif
#endif
    return Py_BytesMain(argc, argv);
}
