// C++ exceptions between compilers: the part for Visual C++ 4.x, compiled
// with its compiler for the processor of the target (see README.md).
// tests/eh_vc4.cpp has the part of clang.
extern "C" int g_dtors;
struct Tracker {
    Tracker() {}
    ~Tracker() { ++g_dtors; }
};
struct VcError {
    int code;
    Tracker t;
    VcError(int c) : code(c) {}
    VcError(const VcError &o) : code(o.code) {}
};

void vc_throw(int v)
{
    Tracker t;
    throw v;
}

void vc_throw_object(int v)
{
    Tracker t;
    throw VcError(v);
}

int vc_catch(void (*f)(int), int v)
{
    Tracker t;
    try {
        Tracker u;
        f(v);
    } catch (int k) {
        return k + 1000;
    }
    return -1;
}

int vc_catch_nested(void (*f)(int), int v)
{
    try {
        f(v);
    } catch (int k) {
        Tracker t;
        try {
            throw k * 2;
        } catch (int j) {
            return j;
        }
    }
    return -1;
}

void vc_pass(void (*f)(int), int v)
{
    Tracker t;
    f(v);
}

int vc_catch_all(void (*f)(int), int v)
{
    try {
        f(v);
    } catch (...) {
        return 1;
    }
    return 0;
}
