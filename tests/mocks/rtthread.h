/*
 * Host test mock of the RT-Thread kernel API.
 *
 * Only the subset used by the drivers under test is provided. The real header
 * lives in rt-thread/include/rtthread.h and cannot be used on the host because
 * it drags in the scheduler and the CPU port layer.
 */
#ifndef __MOCK_RTTHREAD_H__
#define __MOCK_RTTHREAD_H__

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

typedef int8_t   rt_int8_t;
typedef int16_t  rt_int16_t;
typedef int32_t  rt_int32_t;
typedef uint8_t  rt_uint8_t;
typedef uint16_t rt_uint16_t;
typedef uint32_t rt_uint32_t;
typedef int64_t  rt_int64_t;
typedef uint64_t rt_uint64_t;
typedef long     rt_base_t;
typedef unsigned long rt_ubase_t;
typedef rt_base_t     rt_err_t;
typedef rt_uint32_t   rt_time_t;
typedef rt_uint32_t   rt_tick_t;
typedef rt_base_t     rt_flag_t;
typedef rt_ubase_t    rt_size_t;
typedef rt_base_t     rt_off_t;
typedef int           rt_bool_t;

#define RT_TRUE  1
#define RT_FALSE 0
#define RT_NULL  0

#define RT_EOK      0
#define RT_ERROR    1
#define RT_ETIMEOUT 2
#define RT_EFULL    3
#define RT_EEMPTY   4
#define RT_ENOMEM   5
#define RT_ENOSYS   6
#define RT_EBUSY    7
#define RT_EIO      8
#define RT_EINTR    9
#define RT_EINVAL   10

#define RT_TICK_PER_SECOND 1000

#define rt_inline static inline
#define RT_USED
#define RT_WEAK

#define RT_ASSERT(EX) mock_rt_assert((EX) ? 1 : 0, #EX, __FILE__, __LINE__)

/* component/board init sections are no-ops on the host */
#define INIT_BOARD_EXPORT(fn)
#define INIT_PREV_EXPORT(fn)
#define INIT_DEVICE_EXPORT(fn)
#define INIT_COMPONENT_EXPORT(fn)
#define INIT_ENV_EXPORT(fn)
#define INIT_APP_EXPORT(fn)
#define MSH_CMD_EXPORT(cmd, desc)
#define FINSH_FUNCTION_EXPORT(name, desc)

/* device object, only the parts the drivers touch */
enum rt_object_class_type
{
    RT_Object_Class_Device = 0,
};

struct rt_object
{
    char name[8];
    rt_uint8_t type;
    void *user_data;
};

struct rt_device
{
    struct rt_object parent;
    void *user_data;
};
typedef struct rt_device *rt_device_t;

rt_device_t rt_device_find(const char *name);

void *rt_malloc(rt_size_t size);
void *rt_calloc(rt_size_t count, rt_size_t size);
void  rt_free(void *ptr);

rt_int32_t rt_snprintf(char *buf, rt_size_t size, const char *format, ...);
rt_int32_t rt_vsnprintf(char *buf, rt_size_t size, const char *format, va_list args);
void       rt_kprintf(const char *fmt, ...);

void rt_thread_delay(rt_tick_t tick);
void rt_thread_mdelay(rt_int32_t ms);

void rt_interrupt_enter(void);
void rt_interrupt_leave(void);

void mock_rt_assert(int ok, const char *expr, const char *file, int line);

#endif /* __MOCK_RTTHREAD_H__ */
