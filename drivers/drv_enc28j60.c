/*
 * Copyright (c) 2006-2018, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author            Notes
 * 2018-08-27     ZYLX              the first version
 */

#include <drivers/pin.h>
#include <enc28j60.h>
#include "drv_spi.h"
#include "board.h"

int enc28j60_init(void)
{
    rt_err_t result;

    __HAL_RCC_GPIOD_CLK_ENABLE();

    result = rt_hw_spi_device_attach("spi2", "spi21", GPIOD, GPIO_PIN_5);
    if (result != RT_EOK)
    {
        rt_kprintf("enc28j60 init failed! attach spi21 to spi2 error, %d\n", result);
        return result;
    }

    /* attach enc28j60 to spi. spi21 cs - PD6 */
    result = enc28j60_attach("spi21");
    if (result != RT_EOK)
    {
        rt_kprintf("enc28j60 init failed! attach enc28j60 to spi21 error, %d\n", result);
        return result;
    }

    /* init interrupt pin */
    rt_pin_mode(PIN_NRF_IRQ, PIN_MODE_INPUT_PULLUP);
    result = rt_pin_attach_irq(PIN_NRF_IRQ, PIN_IRQ_MODE_FALLING, (void(*)(void*))enc28j60_isr, RT_NULL);
    if (result != RT_EOK)
    {
        rt_kprintf("enc28j60 init failed! attach irq to pin %d error, %d\n", PIN_NRF_IRQ, result);
        return result;
    }

    result = rt_pin_irq_enable(PIN_NRF_IRQ, PIN_IRQ_ENABLE);
    if (result != RT_EOK)
    {
        rt_kprintf("enc28j60 init failed! enable irq of pin %d error, %d\n", PIN_NRF_IRQ, result);
        return result;
    }

    return RT_EOK;
}
INIT_COMPONENT_EXPORT(enc28j60_init);
