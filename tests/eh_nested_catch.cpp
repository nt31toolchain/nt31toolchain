// A try block in a catch block, around a call with a class argument by value
// (on Intel 386 an inalloca argument): after the inner catch, the outer catch
// block continues and returns normally.
#include <cstdio>

struct Arg {
    int value;
    explicit Arg(int v) : value(v) {}
    Arg(const Arg &other) : value(other.value) {}
    ~Arg() {}
};

[[noreturn]] __attribute__((noinline)) void thrower(Arg arg) { throw arg.value; }

int main()
{
    int caught = 0;
    for (int i = 0; i < 3; ++i) {
        try {
            throw 1;
        } catch (int) {
            Arg arg(i + 2);
            try {
                thrower(arg);
            } catch (int value) {
                caught += value;
            }
        }
    }
    bool ok = caught == 2 + 3 + 4;
    std::printf("eh_nested_catch: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 42 : 1;
}
