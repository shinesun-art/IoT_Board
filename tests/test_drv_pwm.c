/*
 * Unit tests for drivers/drv_pwm.c.
 *
 * The driver is compiled into this translation unit so that the static
 * period/pulse conversion helpers can be driven directly, with the timer
 * peripherals backed by plain host memory.
 */
#include <string.h>

#include "test_framework.h"

#include "../drivers/drv_pwm.c"

static struct rt_device_pwm test_device;
static TIM_HandleTypeDef    test_htim;

static void pwm_bind(TIM_TypeDef *instance)
{
    test_htim.Instance = instance;
    test_device.parent.user_data = &test_htim;
}

static rt_err_t pwm_control(int cmd, struct rt_pwm_configuration *configuration)
{
    return drv_pwm_control(&test_device, cmd, configuration);
}

static const struct mock_tim_call *find_tim_call(const char *name)
{
    unsigned int i;

    for (i = 0; i < mock_tim_call_count; i++)
    {
        if (mock_tim_calls[i].name == name || strcmp(mock_tim_calls[i].name, name) == 0)
        {
            return &mock_tim_calls[i];
        }
    }

    return RT_NULL;
}

static void test_set_converts_nanoseconds_to_timer_registers(void)
{
    struct rt_pwm_configuration configuration = {1, 1000000, 500000};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));

    /* 1ms at 80MHz is 80000 ticks, which needs a prescaler of 2 */
    ASSERT_EQ(1, TIM3->PSC);
    ASSERT_EQ(40000 - 1, TIM3->ARR);
    /* a 50% duty cycle */
    ASSERT_EQ(20000 - 1, TIM3->CCR1);
    ASSERT_EQ(0, TIM3->CNT);
    /* the new values are taken over immediately */
    ASSERT_TRUE(find_tim_call("generate_event") != RT_NULL);
    ASSERT_EQ(TIM_EVENTSOURCE_UPDATE, find_tim_call("generate_event")->arg);
}

static void test_set_writes_the_compare_register_of_the_channel(void)
{
    struct rt_pwm_configuration configuration = {3, 1000000, 250000};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));

    /* channel 3 of the pwm device is channel 3 of the timer */
    ASSERT_EQ(10000 - 1, TIM3->CCR3);
    ASSERT_EQ(0, TIM3->CCR1);
}

static void test_set_clamps_a_too_short_period_and_pulse(void)
{
    struct rt_pwm_configuration configuration = {1, 1, 0};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));

    ASSERT_EQ(MIN_PERIOD - 1, TIM3->ARR);
    ASSERT_EQ(MIN_PULSE - 1, TIM3->CCR1);
}

static void test_set_clamps_a_pulse_longer_than_the_period(void)
{
    struct rt_pwm_configuration configuration = {1, 1000, 5000};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));

    /* 1us is 80 ticks and the pulse is limited to the full period */
    ASSERT_EQ(80 - 1, TIM3->ARR);
    ASSERT_EQ(80 - 1, TIM3->CCR1);
}

static void test_set_uses_the_apb2_clock_for_tim15(void)
{
    struct rt_pwm_configuration configuration = {1, 1000, 500};

    pwm_bind(TIM15);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));

    /* tim15 runs at twice the pclk2 frequency, so 1us is 160 ticks */
    ASSERT_EQ(160 - 1, TIM15->ARR);
    ASSERT_EQ(80 - 1, TIM15->CCR1);
}

static void test_get_reads_back_the_period_and_pulse(void)
{
    struct rt_pwm_configuration configuration = {1, 0, 0};

    pwm_bind(TIM3);
    TIM3->PSC = 1;
    TIM3->ARR = 40000 - 1;
    TIM3->CCR1 = 20000 - 1;

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_GET, &configuration));

    ASSERT_EQ(1000000, configuration.period);
    ASSERT_EQ(500000, configuration.pulse);
}

static void test_get_honours_the_clock_division(void)
{
    struct rt_pwm_configuration configuration = {1, 0, 0};

    pwm_bind(TIM3);
    TIM3->PSC = 1;
    TIM3->ARR = 40000 - 1;
    TIM3->CCR1 = 20000 - 1;

    TIM3->CR1 = TIM_CLOCKDIVISION_DIV2;
    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_GET, &configuration));
    ASSERT_EQ(2000000, configuration.period);
    ASSERT_EQ(1000000, configuration.pulse);

    TIM3->CR1 = TIM_CLOCKDIVISION_DIV4;
    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_GET, &configuration));
    ASSERT_EQ(4000000, configuration.period);
    ASSERT_EQ(2000000, configuration.pulse);
}

static void test_get_uses_the_apb2_clock_for_tim16(void)
{
    struct rt_pwm_configuration configuration = {1, 0, 0};

    pwm_bind(TIM16);
    TIM16->PSC = 1;
    TIM16->ARR = 40000 - 1;
    TIM16->CCR1 = 20000 - 1;

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_GET, &configuration));

    ASSERT_EQ(500000, configuration.period);
    ASSERT_EQ(250000, configuration.pulse);
}

static void test_set_and_get_are_symmetric(void)
{
    struct rt_pwm_configuration configuration = {1, 500000, 125000};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_SET, &configuration));
    configuration.period = 0;
    configuration.pulse = 0;
    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_GET, &configuration));

    ASSERT_EQ(500000, configuration.period);
    ASSERT_EQ(125000, configuration.pulse);
}

static void test_enable_starts_the_channel(void)
{
    struct rt_pwm_configuration configuration = {2, 0, 0};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_ENABLE, &configuration));

    ASSERT_EQ(1, mock_tim_call_count);
    ASSERT_TRUE(find_tim_call("pwm_start") != RT_NULL);
    ASSERT_EQ(TIM_CHANNEL_2, find_tim_call("pwm_start")->arg);
    ASSERT_EQ(&test_htim, find_tim_call("pwm_start")->htim);
}

static void test_disable_stops_the_channel(void)
{
    struct rt_pwm_configuration configuration = {4, 0, 0};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EOK, pwm_control(PWM_CMD_DISABLE, &configuration));

    ASSERT_EQ(1, mock_tim_call_count);
    ASSERT_TRUE(find_tim_call("pwm_stop") != RT_NULL);
    ASSERT_EQ(TIM_CHANNEL_4, find_tim_call("pwm_stop")->arg);
}

static void test_control_rejects_an_unknown_command(void)
{
    struct rt_pwm_configuration configuration = {1, 0, 0};

    pwm_bind(TIM3);

    ASSERT_EQ(RT_EINVAL, pwm_control(0, &configuration));
    ASSERT_EQ(0, mock_tim_call_count);
}

static void test_hw_init_configures_the_requested_channels(void)
{
    struct stm32_pwm device = {0};
    unsigned int i;
    unsigned int channel_configs = 0;

    device.tim_handle.Instance = TIM3;
    device.name = "pwm3";
    device.channel = 0x01 | 0x04; /* channel 1 and channel 3 */

    ASSERT_EQ(RT_EOK, stm32_hw_pwm_init(&device));

    for (i = 0; i < mock_tim_call_count; i++)
    {
        if (strcmp(mock_tim_calls[i].name, "config_channel") == 0)
        {
            channel_configs++;
        }
    }
    ASSERT_EQ(2, channel_configs);
    /* the timer is set up as an up counting pwm timer */
    ASSERT_EQ(TIM_COUNTERMODE_UP, device.tim_handle.Init.CounterMode);
    ASSERT_EQ(TIM_CLOCKDIVISION_DIV1, device.tim_handle.Init.ClockDivision);
    /* only overflows generate an update event */
    ASSERT_TRUE((TIM3->CR1 & TIM_CR1_URS) != 0);
    /* the pwm output pin of tim3 is configured as an alternate function */
    ASSERT_EQ(1, mock_gpio_init_count);
    ASSERT_EQ(GPIOB, mock_gpio_inits[0].port);
    ASSERT_EQ(GPIO_PIN_0, mock_gpio_inits[0].init.Pin);
    ASSERT_EQ(GPIO_MODE_AF_PP, mock_gpio_inits[0].init.Mode);
    ASSERT_EQ(GPIO_AF2_TIM3, mock_gpio_inits[0].init.Alternate);
    ASSERT_EQ(0, mock_log_error_count);
}

static void test_hw_init_reports_a_failing_hal(void)
{
    struct stm32_pwm device = {0};

    device.tim_handle.Instance = TIM3;
    device.name = "pwm3";
    device.channel = 0x01;
    mock_tim_status = HAL_ERROR;

    ASSERT_EQ(-RT_ERROR, stm32_hw_pwm_init(&device));

    /* the driver gives up on the first failing step */
    ASSERT_EQ(1, mock_tim_call_count);
    ASSERT_EQ(1, mock_log_error_count);
}

static void test_hw_init_configures_every_requested_channel(void)
{
    struct stm32_pwm device = {0};
    unsigned int i;
    uint32_t expected[4] = {TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4};
    unsigned int channel_configs = 0;

    device.tim_handle.Instance = TIM3;
    device.name = "pwm3";
    device.channel = 0x0f;

    ASSERT_EQ(RT_EOK, stm32_hw_pwm_init(&device));

    for (i = 0; i < mock_tim_call_count; i++)
    {
        if (strcmp(mock_tim_calls[i].name, "config_channel") == 0)
        {
            ASSERT_EQ(expected[channel_configs], mock_tim_calls[i].arg);
            channel_configs++;
        }
    }
    ASSERT_EQ(4, channel_configs);
}

static void test_hw_init_stops_at_the_failing_step(void)
{
    /* base init, clock source, pwm init, master config and the four channels */
    unsigned int step;

    for (step = 1; step <= 8; step++)
    {
        struct stm32_pwm device = {0};

        mock_reset();
        device.tim_handle.Instance = TIM3;
        device.name = "pwm3";
        device.channel = 0x0f;
        mock_tim_fail_call = step;

        ASSERT_EQ(-RT_ERROR, stm32_hw_pwm_init(&device));
        ASSERT_EQ(step, mock_tim_call_count);
        ASSERT_EQ(1, mock_log_error_count);
        /* the pwm pin is only configured once the timer is fully set up */
        ASSERT_EQ(0, mock_gpio_init_count);
    }
}

static void test_init_reports_a_failing_timer(void)
{
    mock_tim_fail_call = 1;

    ASSERT_EQ(-RT_ERROR, stm32_pwm_init());

    /* the timer error and the init error are both logged */
    ASSERT_EQ(2, mock_log_error_count);
}

static void test_init_reports_a_failing_registration(void)
{
    mock_malloc_fail = 1;

    ASSERT_EQ(-RT_ERROR, stm32_pwm_init());

    ASSERT_EQ(1, mock_log_error_count);
}

static void test_init_registers_the_pwm_devices(void)
{
    ASSERT_EQ(RT_EOK, stm32_pwm_init());

    ASSERT_EQ(0, mock_log_error_count);
    /* one device object was allocated and registered */
    ASSERT_TRUE(mock_malloc_count >= 1);
}

void test_drv_pwm_suite(void)
{
    RUN_TEST(test_set_converts_nanoseconds_to_timer_registers);
    RUN_TEST(test_set_writes_the_compare_register_of_the_channel);
    RUN_TEST(test_set_clamps_a_too_short_period_and_pulse);
    RUN_TEST(test_set_clamps_a_pulse_longer_than_the_period);
    RUN_TEST(test_set_uses_the_apb2_clock_for_tim15);
    RUN_TEST(test_get_reads_back_the_period_and_pulse);
    RUN_TEST(test_get_honours_the_clock_division);
    RUN_TEST(test_get_uses_the_apb2_clock_for_tim16);
    RUN_TEST(test_set_and_get_are_symmetric);
    RUN_TEST(test_enable_starts_the_channel);
    RUN_TEST(test_disable_stops_the_channel);
    RUN_TEST(test_control_rejects_an_unknown_command);
    RUN_TEST(test_hw_init_configures_the_requested_channels);
    RUN_TEST(test_hw_init_reports_a_failing_hal);
    RUN_TEST(test_hw_init_configures_every_requested_channel);
    RUN_TEST(test_hw_init_stops_at_the_failing_step);
    RUN_TEST(test_init_reports_a_failing_timer);
    RUN_TEST(test_init_reports_a_failing_registration);
    RUN_TEST(test_init_registers_the_pwm_devices);
}
