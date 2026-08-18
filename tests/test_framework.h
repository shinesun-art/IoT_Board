/*
 * Minimal host test framework for the BSP driver unit tests.
 *
 * Every test case runs with a freshly reset mock environment, reports its
 * failures and lets the suite continue, so a single run shows every problem.
 */
#ifndef __TEST_FRAMEWORK_H__
#define __TEST_FRAMEWORK_H__

#include "mocks/mock_env.h"

void test_case_begin(const char *name);
void test_case_end(void);
void test_check(int ok, const char *expr, const char *file, int line);
void test_check_eq(long long expected, long long actual, const char *expr,
                   const char *file, int line);
void test_check_eq_mem(const void *expected, const void *actual, unsigned long size,
                       const char *expr, const char *file, int line);
int  test_report(void);

#define RUN_TEST(fn)            \
    do {                        \
        test_case_begin(#fn);   \
        mock_reset();           \
        fn();                   \
        test_case_end();        \
    } while (0)

#define ASSERT_TRUE(expr) test_check((expr) ? 1 : 0, #expr, __FILE__, __LINE__)
#define ASSERT_EQ(expected, actual) \
    test_check_eq((long long)(expected), (long long)(actual), #actual, __FILE__, __LINE__)
#define ASSERT_EQ_MEM(expected, actual, size) \
    test_check_eq_mem((expected), (actual), (unsigned long)(size), #actual, __FILE__, __LINE__)

/* suites */
void test_drv_lcd_suite(void);
void test_drv_pwm_suite(void);
void test_drv_gpio_suite(void);

#endif /* __TEST_FRAMEWORK_H__ */
