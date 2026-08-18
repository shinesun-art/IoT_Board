/* Implementation of the mocked RT-Thread and STM32 HAL entry points. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mock_env.h"

struct mock_spi_xfer mock_spi_xfers[MOCK_SPI_MAX_XFER];
unsigned int         mock_spi_xfer_count;
rt_uint8_t           mock_spi_bytes[MOCK_SPI_MAX_BYTES];
rt_size_t            mock_spi_byte_count;
struct rt_spi_configuration mock_spi_config;
unsigned int         mock_spi_configure_count;

struct mock_pin_event mock_pin_writes[MOCK_PIN_MAX_EVENT];
unsigned int          mock_pin_write_count;
struct mock_pin_event mock_pin_modes[MOCK_PIN_MAX_EVENT];
unsigned int          mock_pin_mode_count;
const char           *mock_registered_pin_device;

struct mock_gpio_init_call  mock_gpio_inits[MOCK_HAL_MAX_CALL];
unsigned int                mock_gpio_init_count;
struct mock_gpio_write_call mock_gpio_writes[MOCK_HAL_MAX_CALL];
unsigned int                mock_gpio_write_count;
GPIO_TypeDef               *mock_gpio_deinit_port;
uint16_t                    mock_gpio_deinit_pin;
unsigned int                mock_gpio_deinit_count;
GPIO_PinState               mock_gpio_read_value;

IRQn_Type    mock_nvic_enabled_irq;
unsigned int mock_nvic_enable_count;
IRQn_Type    mock_nvic_disabled_irq;
unsigned int mock_nvic_disable_count;
uint32_t     mock_nvic_priority;

struct mock_tim_call mock_tim_calls[MOCK_HAL_MAX_CALL];
unsigned int         mock_tim_call_count;
HAL_StatusTypeDef    mock_tim_status;
unsigned int         mock_tim_fail_call;

uint32_t mock_pclk1_freq;
uint32_t mock_pclk2_freq;

int          mock_malloc_fail;
unsigned int mock_malloc_count;
unsigned int mock_free_count;

unsigned int mock_log_error_count;
unsigned int mock_assert_fail_count;
unsigned int mock_delay_total_ms;

struct rt_spi_device mock_spi_device;

GPIO_TypeDef mock_gpio_port[8];
TIM_TypeDef  mock_tim2;
TIM_TypeDef  mock_tim3;
TIM_TypeDef  mock_tim15;
TIM_TypeDef  mock_tim16;
TIM_TypeDef  mock_tim17;

int mock_spi_send_fail;

/* value of the last pin written, used to tag SPI transfers */
static rt_base_t mock_last_pin_value;

void mock_reset(void)
{
    memset(mock_spi_xfers, 0, sizeof(mock_spi_xfers));
    mock_spi_xfer_count = 0;
    mock_spi_byte_count = 0;
    memset(&mock_spi_config, 0, sizeof(mock_spi_config));
    mock_spi_configure_count = 0;
    mock_spi_send_fail = 0;

    mock_pin_write_count = 0;
    mock_pin_mode_count = 0;
    mock_registered_pin_device = RT_NULL;
    mock_last_pin_value = -1;

    mock_gpio_init_count = 0;
    mock_gpio_write_count = 0;
    mock_gpio_deinit_count = 0;
    mock_gpio_deinit_port = RT_NULL;
    mock_gpio_deinit_pin = 0;
    mock_gpio_read_value = GPIO_PIN_RESET;

    mock_nvic_enable_count = 0;
    mock_nvic_disable_count = 0;
    mock_nvic_priority = 0;

    mock_tim_call_count = 0;
    mock_tim_status = HAL_OK;
    mock_tim_fail_call = 0;

    mock_pclk1_freq = 80000000U;
    mock_pclk2_freq = 80000000U;

    mock_malloc_fail = 0;
    mock_malloc_count = 0;
    mock_free_count = 0;

    mock_log_error_count = 0;
    mock_assert_fail_count = 0;
    mock_delay_total_ms = 0;

    memset(mock_gpio_port, 0, sizeof(mock_gpio_port));
    memset(&mock_tim2, 0, sizeof(mock_tim2));
    memset(&mock_tim3, 0, sizeof(mock_tim3));
    memset(&mock_tim15, 0, sizeof(mock_tim15));
    memset(&mock_tim16, 0, sizeof(mock_tim16));
    memset(&mock_tim17, 0, sizeof(mock_tim17));
}

const rt_uint8_t *mock_spi_xfer_data(unsigned int index)
{
    if (index >= mock_spi_xfer_count)
    {
        return RT_NULL;
    }

    return &mock_spi_bytes[mock_spi_xfers[index].offset];
}

rt_size_t mock_spi_total_bytes(void)
{
    rt_size_t total = 0;
    unsigned int i;

    for (i = 0; i < mock_spi_xfer_count && i < MOCK_SPI_MAX_XFER; i++)
    {
        total += mock_spi_xfers[i].length;
    }

    return total;
}

/* ------------------------------------------------------- RT-Thread kernel -- */

void mock_rt_assert(int ok, const char *expr, const char *file, int line)
{
    if (!ok)
    {
        mock_assert_fail_count++;
        fprintf(stderr, "RT_ASSERT(%s) failed at %s:%d\n", expr, file, line);
    }
}

rt_device_t rt_device_find(const char *name)
{
    (void)name;
    return (rt_device_t)&mock_spi_device;
}

void *rt_malloc(rt_size_t size)
{
    mock_malloc_count++;
    if (mock_malloc_fail)
    {
        return RT_NULL;
    }

    return malloc(size);
}

void *rt_calloc(rt_size_t count, rt_size_t size)
{
    mock_malloc_count++;
    if (mock_malloc_fail)
    {
        return RT_NULL;
    }

    return calloc(count, size);
}

void rt_free(void *ptr)
{
    mock_free_count++;
    free(ptr);
}

rt_int32_t rt_snprintf(char *buf, rt_size_t size, const char *format, ...)
{
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(buf, size, format, args);
    va_end(args);

    return length;
}

rt_int32_t rt_vsnprintf(char *buf, rt_size_t size, const char *format, va_list args)
{
    return vsnprintf(buf, size, format, args);
}

void rt_kprintf(const char *fmt, ...)
{
    (void)fmt;
}

void rt_thread_delay(rt_tick_t tick)
{
    mock_delay_total_ms += tick * (1000 / RT_TICK_PER_SECOND);
}

void rt_thread_mdelay(rt_int32_t ms)
{
    mock_delay_total_ms += (unsigned int)ms;
}

void rt_interrupt_enter(void)
{
}

void rt_interrupt_leave(void)
{
}

rt_base_t rt_hw_interrupt_disable(void)
{
    return 0;
}

void rt_hw_interrupt_enable(rt_base_t level)
{
    (void)level;
}

/* ----------------------------------------------------- RT-Thread devices --- */

int rt_device_pin_register(const char *name, const struct rt_pin_ops *ops, void *user_data)
{
    (void)ops;
    (void)user_data;
    mock_registered_pin_device = name;

    return RT_EOK;
}

void rt_pin_mode(rt_base_t pin, rt_base_t mode)
{
    if (mock_pin_mode_count < MOCK_PIN_MAX_EVENT)
    {
        mock_pin_modes[mock_pin_mode_count].pin = pin;
        mock_pin_modes[mock_pin_mode_count].value = mode;
    }
    mock_pin_mode_count++;
}

void rt_pin_write(rt_base_t pin, rt_base_t value)
{
    if (mock_pin_write_count < MOCK_PIN_MAX_EVENT)
    {
        mock_pin_writes[mock_pin_write_count].pin = pin;
        mock_pin_writes[mock_pin_write_count].value = value;
    }
    mock_pin_write_count++;
    mock_last_pin_value = value;
}

int rt_pin_read(rt_base_t pin)
{
    (void)pin;
    return PIN_LOW;
}

rt_err_t rt_spi_configure(struct rt_spi_device *device, struct rt_spi_configuration *cfg)
{
    (void)device;
    mock_spi_config = *cfg;
    mock_spi_configure_count++;

    return RT_EOK;
}

rt_size_t rt_spi_send(struct rt_spi_device *device, const void *send_buf, rt_size_t length)
{
    (void)device;

    if (mock_spi_send_fail)
    {
        return 0;
    }

    if (mock_spi_xfer_count < MOCK_SPI_MAX_XFER && mock_spi_byte_count + length <= MOCK_SPI_MAX_BYTES)
    {
        mock_spi_xfers[mock_spi_xfer_count].dc = (int)mock_last_pin_value;
        mock_spi_xfers[mock_spi_xfer_count].length = length;
        mock_spi_xfers[mock_spi_xfer_count].offset = mock_spi_byte_count;
        memcpy(&mock_spi_bytes[mock_spi_byte_count], send_buf, length);
        mock_spi_byte_count += length;
        mock_spi_xfer_count++;
    }
    else
    {
        /* keep counting so that tests can detect the overflow */
        mock_spi_xfer_count++;
    }

    return length;
}

rt_err_t rt_hw_spi_device_attach(const char *bus_name, const char *device_name,
                                 GPIO_TypeDef *cs_gpiox, uint16_t cs_gpio_pin)
{
    (void)bus_name;
    (void)device_name;
    (void)cs_gpiox;
    (void)cs_gpio_pin;

    return RT_EOK;
}

rt_err_t rt_device_pwm_register(struct rt_device_pwm *device, const char *name,
                               const struct rt_pwm_ops *ops, const void *user_data)
{
    if (device == RT_NULL)
    {
        return -RT_EINVAL;
    }

    device->ops = ops;
    device->parent.user_data = (void *)user_data;
    strncpy(device->parent.parent.name, name, sizeof(device->parent.parent.name) - 1);

    return RT_EOK;
}

/* ---------------------------------------------------------------- HAL ----- */

void HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    if (mock_gpio_init_count < MOCK_HAL_MAX_CALL)
    {
        mock_gpio_inits[mock_gpio_init_count].port = GPIOx;
        mock_gpio_inits[mock_gpio_init_count].init = *GPIO_Init;
    }
    mock_gpio_init_count++;
}

void HAL_GPIO_DeInit(GPIO_TypeDef *GPIOx, uint32_t GPIO_Pin)
{
    mock_gpio_deinit_port = GPIOx;
    mock_gpio_deinit_pin = (uint16_t)GPIO_Pin;
    mock_gpio_deinit_count++;
}

void HAL_GPIO_WritePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
    if (mock_gpio_write_count < MOCK_HAL_MAX_CALL)
    {
        mock_gpio_writes[mock_gpio_write_count].port = GPIOx;
        mock_gpio_writes[mock_gpio_write_count].pin = GPIO_Pin;
        mock_gpio_writes[mock_gpio_write_count].state = PinState;
    }
    mock_gpio_write_count++;
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
    (void)GPIOx;
    (void)GPIO_Pin;

    return mock_gpio_read_value;
}

void HAL_GPIO_EXTI_IRQHandler(uint16_t GPIO_Pin)
{
    HAL_GPIO_EXTI_Callback(GPIO_Pin);
}

void HAL_NVIC_SetPriority(IRQn_Type IRQn, uint32_t PreemptPriority, uint32_t SubPriority)
{
    (void)IRQn;
    (void)SubPriority;
    mock_nvic_priority = PreemptPriority;
}

void HAL_NVIC_EnableIRQ(IRQn_Type IRQn)
{
    mock_nvic_enabled_irq = IRQn;
    mock_nvic_enable_count++;
}

void HAL_NVIC_DisableIRQ(IRQn_Type IRQn)
{
    mock_nvic_disabled_irq = IRQn;
    mock_nvic_disable_count++;
}

static HAL_StatusTypeDef mock_tim_record(const char *name, TIM_HandleTypeDef *htim, uint32_t arg)
{
    if (mock_tim_call_count < MOCK_HAL_MAX_CALL)
    {
        mock_tim_calls[mock_tim_call_count].name = name;
        mock_tim_calls[mock_tim_call_count].htim = htim;
        mock_tim_calls[mock_tim_call_count].arg = arg;
    }
    mock_tim_call_count++;

    if (mock_tim_fail_call == mock_tim_call_count)
    {
        return HAL_ERROR;
    }

    return mock_tim_status;
}

HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *htim)
{
    return mock_tim_record("base_init", htim, 0);
}

HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim)
{
    return mock_tim_record("pwm_init", htim, 0);
}

HAL_StatusTypeDef HAL_TIM_ConfigClockSource(TIM_HandleTypeDef *htim, TIM_ClockConfigTypeDef *sClockSourceConfig)
{
    return mock_tim_record("config_clock", htim, sClockSourceConfig->ClockSource);
}

HAL_StatusTypeDef HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *htim, TIM_MasterConfigTypeDef *sMasterConfig)
{
    return mock_tim_record("master_config", htim, sMasterConfig->MasterOutputTrigger);
}

HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim, TIM_OC_InitTypeDef *sConfig, uint32_t Channel)
{
    (void)sConfig;
    return mock_tim_record("config_channel", htim, Channel);
}

HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    return mock_tim_record("pwm_start", htim, Channel);
}

HAL_StatusTypeDef HAL_TIM_PWM_Stop(TIM_HandleTypeDef *htim, uint32_t Channel)
{
    return mock_tim_record("pwm_stop", htim, Channel);
}

HAL_StatusTypeDef HAL_TIM_GenerateEvent(TIM_HandleTypeDef *htim, uint32_t EventSource)
{
    return mock_tim_record("generate_event", htim, EventSource);
}

uint32_t HAL_RCC_GetPCLK1Freq(void)
{
    return mock_pclk1_freq;
}

uint32_t HAL_RCC_GetPCLK2Freq(void)
{
    return mock_pclk2_freq;
}
