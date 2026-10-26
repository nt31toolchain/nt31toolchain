/* The tests with the µnit framework (third_party/munit): a test function and
   the main function.

   µnit gives the result "success" for a test that ended with an error of
   the framework itself (for example no file for the output of the test).
   The main function here also counts the tests that ran to their end. */
#ifndef NT31_MUNIT_H
#define NT31_MUNIT_H
#include <stdlib.h>

#include "munit.h"

static int nt31_tests_completed;

/* TEST(name) { ...; }: a test function. An assertion that fails ends it. */
#define TEST(name) \
    static void name##_body(void); \
    static MunitResult name(const MunitParameter parameters[], void *fixture) \
    { \
        name##_body(); \
        ++nt31_tests_completed; \
        return MUNIT_OK; \
    } \
    static void name##_body(void)

#define CHECK(condition) munit_assert(condition)

#define NT31_TEST_ENTRY(name) {"/" #name, name, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL}
#define NT31_TEST_END {NULL, NULL, NULL, NULL, MUNIT_TEST_OPTION_NONE, NULL}

/* The main function of a test program: the exit code 42 if all tests of
   the array passed. */
#define NT31_TEST_MAIN(suite_name, tests) \
    int main(int argc, char **argv) \
    { \
        const MunitSuite suite = {suite_name, tests, NULL, 1, MUNIT_SUITE_OPTION_NONE}; \
        int expected = (int)(sizeof(tests) / sizeof(tests[0])) - 1; \
        int result = munit_suite_main(&suite, NULL, argc, argv); \
        return result == EXIT_SUCCESS && nt31_tests_completed == expected ? 42 : 1; \
    }
#endif
