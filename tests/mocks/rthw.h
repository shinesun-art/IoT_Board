/* Host test mock of rt-thread/include/rthw.h */
#ifndef __MOCK_RTHW_H__
#define __MOCK_RTHW_H__

#include <rtthread.h>

rt_base_t rt_hw_interrupt_disable(void);
void      rt_hw_interrupt_enable(rt_base_t level);

#endif /* __MOCK_RTHW_H__ */
