/*
 * Host test mock of rt-thread/include/rtdbg.h.
 *
 * Log output is dropped, but the number of error level logs is counted so that
 * tests can assert on error paths.
 */
#ifndef __MOCK_RTDBG_H__
#define __MOCK_RTDBG_H__

#include <rtthread.h>

extern unsigned int mock_log_error_count;

#define LOG_D(...) do { } while (0)
#define LOG_I(...) do { } while (0)
#define LOG_W(...) do { } while (0)
#define LOG_E(...) do { mock_log_error_count++; } while (0)
#define LOG_RAW(...) do { } while (0)
#define LOG_HEX(...) do { } while (0)

#define dbg_log(...) do { } while (0)
#define dbg_here     do { } while (0)
#define dbg_enter    do { } while (0)
#define dbg_exit     do { } while (0)

#define DBG_ERROR   0
#define DBG_WARNING 1
#define DBG_INFO    2
#define DBG_LOG     3

#endif /* __MOCK_RTDBG_H__ */
