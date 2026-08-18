/*
 * Unit tests for drivers/drv_gpio.c.
 *
 * The driver is compiled into this translation unit so that the pin table
 * lookup and the interrupt bookkeeping can be tested through the rt_pin_ops
 * that the driver registers.
 */
#include <string.h>

#include "test_framework.h"

#include "../drivers/drv_gpio.c"

#define PIN_PA0  GET_PIN(A, 0)
#define PIN_PB0  GET_PIN(B, 0)
#define PIN_PB4  GET_PIN(B, 4)
#define PIN_PB5  GET_PIN(B, 5)
#define PIN_PB6  GET_PIN(B, 6)
#define PIN_PC13 GET_PIN(C, 13)
#define PIN_PH15 GET_PIN(H, 15)
#define PIN_INVALID 200

static unsigned int irq_hits;
static void        *irq_args;

static void irq_handler(void *args)
{
    irq_hits++;
    irq_args = args;
}

static void detach_all(void)
{
    rt_int32_t i;

    for (i = 0; i < (rt_int32_t)ITEM_NUM(pin_irq_hdr_tab); i++)
    {
        pin_irq_hdr_tab[i].pin = -1;
        pin_irq_hdr_tab[i].hdr = RT_NULL;
        pin_irq_hdr_tab[i].mode = 0;
        pin_irq_hdr_tab[i].args = RT_NULL;
    }
    pin_irq_enable_mask = 0;
    irq_hits = 0;
    irq_args = RT_NULL;
}

static void test_get_pin_macro_maps_ports_to_indexes(void)
{
    ASSERT_EQ(0, PIN_PA0);
    ASSERT_EQ(16, PIN_PB0);
    ASSERT_EQ(20, PIN_PB4);
    ASSERT_EQ(45, PIN_PC13);
    ASSERT_EQ(127, PIN_PH15);
}

static void test_pin_table_lookup(void)
{
    ASSERT_TRUE(get_pin(PIN_PB4) != RT_NULL);
    ASSERT_EQ(GPIOB, get_pin(PIN_PB4)->gpio);
    ASSERT_EQ(GPIO_PIN_4, get_pin(PIN_PB4)->pin);
    ASSERT_EQ(PIN_PB4, get_pin(PIN_PB4)->index);
    /* out of range pins have no entry */
    ASSERT_TRUE(get_pin(PIN_INVALID) == RT_NULL);
}

static void test_bit2bitno_maps_one_hot_pins(void)
{
    ASSERT_EQ(0, bit2bitno(GPIO_PIN_0));
    ASSERT_EQ(4, bit2bitno(GPIO_PIN_4));
    ASSERT_EQ(15, bit2bitno(GPIO_PIN_15));
    ASSERT_EQ(-1, bit2bitno(0));
}

static void test_get_pin_irq_map_returns_the_exti_line(void)
{
    ASSERT_EQ(EXTI0_IRQn, get_pin_irq_map(GPIO_PIN_0)->irqno);
    ASSERT_EQ(EXTI9_5_IRQn, get_pin_irq_map(GPIO_PIN_5)->irqno);
    ASSERT_EQ(EXTI15_10_IRQn, get_pin_irq_map(GPIO_PIN_15)->irqno);
    ASSERT_TRUE(get_pin_irq_map(0) == RT_NULL);
}

static void test_pin_write_drives_the_port(void)
{
    _stm32_pin_ops.pin_write(RT_NULL, PIN_PB4, PIN_HIGH);

    ASSERT_EQ(1, mock_gpio_write_count);
    ASSERT_EQ(GPIOB, mock_gpio_writes[0].port);
    ASSERT_EQ(GPIO_PIN_4, mock_gpio_writes[0].pin);
    ASSERT_EQ(GPIO_PIN_SET, mock_gpio_writes[0].state);

    _stm32_pin_ops.pin_write(RT_NULL, PIN_PB4, PIN_LOW);
    ASSERT_EQ(GPIO_PIN_RESET, mock_gpio_writes[1].state);
}

static void test_pin_write_ignores_an_invalid_pin(void)
{
    _stm32_pin_ops.pin_write(RT_NULL, PIN_INVALID, PIN_HIGH);

    ASSERT_EQ(0, mock_gpio_write_count);
}

static void test_pin_read_returns_the_port_state(void)
{
    mock_gpio_read_value = GPIO_PIN_SET;
    ASSERT_EQ(PIN_HIGH, _stm32_pin_ops.pin_read(RT_NULL, PIN_PC13));

    mock_gpio_read_value = GPIO_PIN_RESET;
    ASSERT_EQ(PIN_LOW, _stm32_pin_ops.pin_read(RT_NULL, PIN_PC13));
}

static void test_pin_read_of_an_invalid_pin_is_low(void)
{
    mock_gpio_read_value = GPIO_PIN_SET;

    ASSERT_EQ(PIN_LOW, _stm32_pin_ops.pin_read(RT_NULL, PIN_INVALID));
}

static void test_pin_mode_configures_the_port(void)
{
    _stm32_pin_ops.pin_mode(RT_NULL, PIN_PB0, PIN_MODE_OUTPUT);
    ASSERT_EQ(GPIO_PIN_0, mock_gpio_inits[0].init.Pin);
    ASSERT_EQ(GPIO_MODE_OUTPUT_PP, mock_gpio_inits[0].init.Mode);
    ASSERT_EQ(GPIO_NOPULL, mock_gpio_inits[0].init.Pull);
    ASSERT_EQ(GPIO_SPEED_FREQ_HIGH, mock_gpio_inits[0].init.Speed);

    _stm32_pin_ops.pin_mode(RT_NULL, PIN_PB0, PIN_MODE_INPUT);
    ASSERT_EQ(GPIO_MODE_INPUT, mock_gpio_inits[1].init.Mode);
    ASSERT_EQ(GPIO_NOPULL, mock_gpio_inits[1].init.Pull);

    _stm32_pin_ops.pin_mode(RT_NULL, PIN_PB0, PIN_MODE_INPUT_PULLUP);
    ASSERT_EQ(GPIO_MODE_INPUT, mock_gpio_inits[2].init.Mode);
    ASSERT_EQ(GPIO_PULLUP, mock_gpio_inits[2].init.Pull);

    _stm32_pin_ops.pin_mode(RT_NULL, PIN_PB0, PIN_MODE_INPUT_PULLDOWN);
    ASSERT_EQ(GPIO_MODE_INPUT, mock_gpio_inits[3].init.Mode);
    ASSERT_EQ(GPIO_PULLDOWN, mock_gpio_inits[3].init.Pull);

    _stm32_pin_ops.pin_mode(RT_NULL, PIN_PB0, PIN_MODE_OUTPUT_OD);
    ASSERT_EQ(GPIO_MODE_OUTPUT_OD, mock_gpio_inits[4].init.Mode);
    ASSERT_EQ(GPIO_NOPULL, mock_gpio_inits[4].init.Pull);

    ASSERT_EQ(5, mock_gpio_init_count);
}

static void test_pin_mode_ignores_an_invalid_pin(void)
{
    _stm32_pin_ops.pin_mode(RT_NULL, PIN_INVALID, PIN_MODE_OUTPUT);

    ASSERT_EQ(0, mock_gpio_init_count);
}

static void test_attach_irq_stores_the_handler(void)
{
    detach_all();

    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4,
                                                    PIN_IRQ_MODE_RISING, irq_handler, &irq_hits));
    ASSERT_EQ(PIN_PB4, pin_irq_hdr_tab[4].pin);
    ASSERT_EQ(PIN_IRQ_MODE_RISING, pin_irq_hdr_tab[4].mode);
    ASSERT_TRUE(pin_irq_hdr_tab[4].hdr == irq_handler);
    ASSERT_TRUE(pin_irq_hdr_tab[4].args == &irq_hits);

    /* attaching the very same handler again is not an error */
    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4,
                                                    PIN_IRQ_MODE_RISING, irq_handler, &irq_hits));
}

static void test_attach_irq_rejects_a_second_handler(void)
{
    detach_all();

    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4,
                                                    PIN_IRQ_MODE_RISING, irq_handler, RT_NULL));
    /* pa4 shares the exti line with pb4 */
    ASSERT_EQ(RT_EBUSY, _stm32_pin_ops.pin_attach_irq(RT_NULL, GET_PIN(A, 4),
                                                      PIN_IRQ_MODE_RISING, irq_handler, RT_NULL));
}

static void test_attach_irq_rejects_an_invalid_pin(void)
{
    detach_all();

    ASSERT_EQ(RT_ENOSYS, _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_INVALID,
                                                       PIN_IRQ_MODE_RISING, irq_handler, RT_NULL));
}

static void test_detach_irq_clears_the_handler(void)
{
    detach_all();

    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);

    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_detach_irq(RT_NULL, PIN_PB4));
    ASSERT_EQ(-1, pin_irq_hdr_tab[4].pin);
    ASSERT_TRUE(pin_irq_hdr_tab[4].hdr == RT_NULL);

    /* detaching an unused pin succeeds as well */
    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_detach_irq(RT_NULL, PIN_PB4));
    ASSERT_EQ(RT_ENOSYS, _stm32_pin_ops.pin_detach_irq(RT_NULL, PIN_INVALID));
}

static void test_irq_enable_configures_the_trigger_edge(void)
{
    detach_all();

    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_ENABLE));
    ASSERT_EQ(GPIOB, mock_gpio_inits[0].port);
    ASSERT_EQ(GPIO_PIN_4, mock_gpio_inits[0].init.Pin);
    ASSERT_EQ(GPIO_MODE_IT_RISING, mock_gpio_inits[0].init.Mode);
    ASSERT_EQ(GPIO_PULLDOWN, mock_gpio_inits[0].init.Pull);
    ASSERT_EQ(EXTI4_IRQn, mock_nvic_enabled_irq);
    ASSERT_EQ(1, mock_nvic_enable_count);
    ASSERT_EQ(5, mock_nvic_priority);
    ASSERT_TRUE((pin_irq_enable_mask & GPIO_PIN_4) != 0);

    detach_all();
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4, PIN_IRQ_MODE_FALLING, irq_handler, RT_NULL);
    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_ENABLE));
    ASSERT_EQ(GPIO_MODE_IT_FALLING, mock_gpio_inits[1].init.Mode);
    ASSERT_EQ(GPIO_PULLUP, mock_gpio_inits[1].init.Pull);

    detach_all();
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4, PIN_IRQ_MODE_RISING_FALLING, irq_handler, RT_NULL);
    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_ENABLE));
    ASSERT_EQ(GPIO_MODE_IT_RISING_FALLING, mock_gpio_inits[2].init.Mode);
    ASSERT_EQ(GPIO_NOPULL, mock_gpio_inits[2].init.Pull);
}

static void test_irq_enable_requires_an_attached_handler(void)
{
    detach_all();

    ASSERT_EQ(RT_ENOSYS, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_ENABLE));
    ASSERT_EQ(0, mock_nvic_enable_count);
    ASSERT_EQ(RT_ENOSYS, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_INVALID, PIN_IRQ_ENABLE));
}

static void test_irq_enable_rejects_an_unknown_request(void)
{
    detach_all();

    ASSERT_EQ(-RT_ENOSYS, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, 0x55));
}

static void test_irq_disable_deinitialises_the_pin(void)
{
    detach_all();

    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB4, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_ENABLE);

    ASSERT_EQ(RT_EOK, _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB4, PIN_IRQ_DISABLE));
    ASSERT_EQ(GPIOB, mock_gpio_deinit_port);
    ASSERT_EQ(GPIO_PIN_4, mock_gpio_deinit_pin);
    ASSERT_EQ(0, pin_irq_enable_mask & GPIO_PIN_4);
    /* exti4 has a dedicated vector, so it is masked right away */
    ASSERT_EQ(1, mock_nvic_disable_count);
    ASSERT_EQ(EXTI4_IRQn, mock_nvic_disabled_irq);
}

static void test_irq_disable_keeps_a_shared_vector_enabled(void)
{
    detach_all();

    /* pb5 and pb6 share the exti9_5 vector */
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB5, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB6, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB5, PIN_IRQ_ENABLE);
    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB6, PIN_IRQ_ENABLE);

    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB5, PIN_IRQ_DISABLE);
    ASSERT_EQ(0, mock_nvic_disable_count);

    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PB6, PIN_IRQ_DISABLE);
    ASSERT_EQ(1, mock_nvic_disable_count);
    ASSERT_EQ(EXTI9_5_IRQn, mock_nvic_disabled_irq);
}

static void test_irq_disable_keeps_the_high_vector_enabled(void)
{
    detach_all();

    /* pc13 and pd14 share the exti15_10 vector */
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PC13, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_attach_irq(RT_NULL, GET_PIN(D, 14), PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PC13, PIN_IRQ_ENABLE);
    _stm32_pin_ops.pin_irq_enable(RT_NULL, GET_PIN(D, 14), PIN_IRQ_ENABLE);

    _stm32_pin_ops.pin_irq_enable(RT_NULL, PIN_PC13, PIN_IRQ_DISABLE);
    ASSERT_EQ(0, mock_nvic_disable_count);

    _stm32_pin_ops.pin_irq_enable(RT_NULL, GET_PIN(D, 14), PIN_IRQ_DISABLE);
    ASSERT_EQ(1, mock_nvic_disable_count);
    ASSERT_EQ(EXTI15_10_IRQn, mock_nvic_disabled_irq);
}

static void test_exti_callback_runs_the_attached_handler(void)
{
    detach_all();

    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB0, PIN_IRQ_MODE_RISING, irq_handler, &irq_hits);

    HAL_GPIO_EXTI_Callback(GPIO_PIN_0);

    ASSERT_EQ(1, irq_hits);
    ASSERT_TRUE(irq_args == &irq_hits);

    /* the vector handler dispatches the same way */
    EXTI0_IRQHandler();
    ASSERT_EQ(2, irq_hits);

    /* lines without a handler are silently ignored */
    EXTI1_IRQHandler();
    ASSERT_EQ(2, irq_hits);
}

static void test_exti_vectors_dispatch_their_lines(void)
{
    detach_all();

    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PB5, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);
    _stm32_pin_ops.pin_attach_irq(RT_NULL, PIN_PC13, PIN_IRQ_MODE_RISING, irq_handler, RT_NULL);

    EXTI2_IRQHandler();
    EXTI3_IRQHandler();
    EXTI4_IRQHandler();
    ASSERT_EQ(0, irq_hits);

    EXTI9_5_IRQHandler();
    ASSERT_EQ(1, irq_hits);

    EXTI15_10_IRQHandler();
    ASSERT_EQ(2, irq_hits);
}

static void test_hw_pin_init_registers_the_device(void)
{
    ASSERT_EQ(RT_EOK, rt_hw_pin_init());

    ASSERT_TRUE(mock_registered_pin_device != RT_NULL);
    ASSERT_EQ(0, strcmp(mock_registered_pin_device, "pin"));
}

void test_drv_gpio_suite(void)
{
    RUN_TEST(test_get_pin_macro_maps_ports_to_indexes);
    RUN_TEST(test_pin_table_lookup);
    RUN_TEST(test_bit2bitno_maps_one_hot_pins);
    RUN_TEST(test_get_pin_irq_map_returns_the_exti_line);
    RUN_TEST(test_pin_write_drives_the_port);
    RUN_TEST(test_pin_write_ignores_an_invalid_pin);
    RUN_TEST(test_pin_read_returns_the_port_state);
    RUN_TEST(test_pin_read_of_an_invalid_pin_is_low);
    RUN_TEST(test_pin_mode_configures_the_port);
    RUN_TEST(test_pin_mode_ignores_an_invalid_pin);
    RUN_TEST(test_attach_irq_stores_the_handler);
    RUN_TEST(test_attach_irq_rejects_a_second_handler);
    RUN_TEST(test_attach_irq_rejects_an_invalid_pin);
    RUN_TEST(test_detach_irq_clears_the_handler);
    RUN_TEST(test_irq_enable_configures_the_trigger_edge);
    RUN_TEST(test_irq_enable_requires_an_attached_handler);
    RUN_TEST(test_irq_enable_rejects_an_unknown_request);
    RUN_TEST(test_irq_disable_deinitialises_the_pin);
    RUN_TEST(test_irq_disable_keeps_a_shared_vector_enabled);
    RUN_TEST(test_irq_disable_keeps_the_high_vector_enabled);
    RUN_TEST(test_exti_callback_runs_the_attached_handler);
    RUN_TEST(test_exti_vectors_dispatch_their_lines);
    RUN_TEST(test_hw_pin_init_registers_the_device);
}
