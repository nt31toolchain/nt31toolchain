// C++ exceptions between compilers, part of clang: eh_vc4_part.obj comes
// from Visual C++ 4.x (vc4/eh_vc4_part.cpp). Returns 42 when all cases
// pass.
#include <stdio.h>

extern "C" int g_dtors = 0;
struct Tracker {
    ~Tracker() { ++g_dtors; }
};
struct VcError {
    int code;
    Tracker t;
    VcError(int c) : code(c) {}
    VcError(const VcError &o) : code(o.code) {}
};

void vc_throw(int v);
void vc_throw_object(int v);
int vc_catch(void (*f)(int), int v);
int vc_catch_nested(void (*f)(int), int v);
void vc_pass(void (*f)(int), int v);
int vc_catch_all(void (*f)(int), int v);

static void our_throw(int v)
{
    Tracker t;
    throw v;
}

static void our_pass_vc(int v)
{
    Tracker t;
    vc_throw(v);
}

static int check(int n, int r, bool ok)
{
    printf("case %d: %s (result %d, destructors %d)\n", n, ok ? "ok" : "FAIL", r, g_dtors);
    fflush(stdout);
    return ok ? 0 : 1 << n;
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    int fails = 0, r = -1;

    g_dtors = 0;
    try { vc_throw(5); } catch (int k) { r = k; }
    fails |= check(1, r, r == 5 && g_dtors == 1);

    g_dtors = 0;
    r = vc_catch(our_throw, 7);
    fails |= check(2, r, r == 1007 && g_dtors == 3);

    g_dtors = 0;
    r = vc_catch_nested(our_throw, 4);
    fails |= check(3, r, r == 8 && g_dtors == 2);

    g_dtors = 0;
    r = -1;
    try { vc_pass(our_throw, 9); } catch (int k) { r = k; }
    fails |= check(4, r, r == 9 && g_dtors == 2);

    g_dtors = 0;
    r = vc_catch(our_pass_vc, 3);
    fails |= check(5, r, r == 1003 && g_dtors == 4);

    g_dtors = 0;
    r = -1;
    try { vc_throw_object(11); } catch (VcError &e) { r = e.code; }
    fails |= check(6, r, r == 11 && g_dtors == 2);

    g_dtors = 0;
    r = vc_catch_all(vc_throw_object, 1);
    fails |= check(7, r, r == 1 && g_dtors == 2);

    for (int i = 0; i < 3; ++i) {
        g_dtors = 0;
        r = vc_catch(our_throw, i);
        fails |= check(8, r, r == 1000 + i && g_dtors == 3);
    }

    printf("vc4 interop: %s\n", fails ? "FAIL" : "PASS");
    return fails ? 1 : 42;
}
