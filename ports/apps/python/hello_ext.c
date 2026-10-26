/*
 * A small extension module for the shared build of the CPython port: an
 * example of the command line, and a test of the import library.
 *
 *   <triple>-clang -shared -O2 -include nt31_python.h -I include \
 *       -I <build> -I <cpython>/Include -I <cpython>/PC \
 *       hello_ext.c <build>/python313.lib -o hello_ext.pyd
 *
 */
#define PY_SSIZE_T_CLEAN
#include <Python.h>

static PyObject *
hello_greet(PyObject *module, PyObject *args)
{
    const char *name;

    if (!PyArg_ParseTuple(args, "s", &name))
        return NULL;
    return PyUnicode_FromFormat("Hello, %s, from Windows NT %d.%d",
                                name, (int)LOBYTE(LOWORD(GetVersion())),
                                (int)HIBYTE(LOWORD(GetVersion())));
}

static PyObject *
hello_fail(PyObject *module, PyObject *unused)
{
    PyErr_SetString(PyExc_ValueError, "raised in an extension module");
    return NULL;
}

static PyMethodDef hello_methods[] = {
    {"greet", hello_greet, METH_VARARGS, "Returns a greeting."},
    {"fail", hello_fail, METH_NOARGS, "Raises ValueError."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef hello_module = {
    PyModuleDef_HEAD_INIT, "hello_ext", "Example extension module.", -1,
    hello_methods
};

PyMODINIT_FUNC
PyInit_hello_ext(void)
{
    PyObject *module = PyModule_Create(&hello_module);

    if (module != NULL && PyModule_AddIntConstant(module, "answer", 42) < 0) {
        Py_DECREF(module);
        return NULL;
    }
    return module;
}
