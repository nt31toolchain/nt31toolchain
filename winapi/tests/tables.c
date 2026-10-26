/* Runs the generated tests of the table functions (gen_shims.py --tests):
   each function with a mock of the system function, and each fallback that
   is a constant result. */
#include <stdio.h>

#include "nt31_munit.h"

#define TABLE(name) int nt31_table_tests_##name(int *count);
#include "tables.h"
#undef TABLE

TEST(all_tables)
{
    int failures = 0, checks = 0, total = 0;

#define TABLE(name) \
    failures += nt31_table_tests_##name(&checks); \
    total += checks; \
    printf("table %s: %d checks\n", #name, checks);
#include "tables.h"
#undef TABLE
    munit_assert_int(total, >, 500);
    munit_assert_int(failures, ==, 0);
}

static MunitTest tests[] = {NT31_TEST_ENTRY(all_tables), NT31_TEST_END};

NT31_TEST_MAIN("/winapi_tables", tests)
