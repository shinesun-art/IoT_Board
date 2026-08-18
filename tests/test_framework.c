#include <stdio.h>
#include <string.h>

#include "test_framework.h"

static const char  *current_case;
static unsigned int current_failures;
static unsigned int total_cases;
static unsigned int failed_cases;
static unsigned int total_checks;
static unsigned int failed_checks;

void test_case_begin(const char *name)
{
    current_case = name;
    current_failures = 0;
    total_cases++;
}

void test_case_end(void)
{
    if (current_failures == 0)
    {
        printf("  ok   %s\n", current_case);
    }
    else
    {
        failed_cases++;
        printf("  FAIL %s (%u failed checks)\n", current_case, current_failures);
    }
    current_case = NULL;
}

static void test_fail(const char *file, int line)
{
    current_failures++;
    failed_checks++;
    printf("       at %s:%d\n", file, line);
}

void test_check(int ok, const char *expr, const char *file, int line)
{
    total_checks++;
    if (!ok)
    {
        printf("       %s: expected true: %s\n", current_case, expr);
        test_fail(file, line);
    }
}

void test_check_eq(long long expected, long long actual, const char *expr,
                   const char *file, int line)
{
    total_checks++;
    if (expected != actual)
    {
        printf("       %s: %s == %lld, expected %lld\n", current_case, expr, actual, expected);
        test_fail(file, line);
    }
}

void test_check_eq_mem(const void *expected, const void *actual, unsigned long size,
                       const char *expr, const char *file, int line)
{
    total_checks++;
    if (actual == NULL || memcmp(expected, actual, size) != 0)
    {
        printf("       %s: %s differs from the expected %lu bytes\n", current_case, expr, size);
        test_fail(file, line);
    }
}

int test_report(void)
{
    printf("\n%u cases (%u failed), %u checks (%u failed)\n",
           total_cases, failed_cases, total_checks, failed_checks);

    return failed_cases == 0 ? 0 : 1;
}
