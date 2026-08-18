/*
 * Recording layer shared by the host unit tests.
 *
 * The mocked RT-Thread and HAL entry points record what the driver under test
 * did (SPI traffic, pin writes, HAL calls) and allow the test to inject
 * failures (out of memory, HAL errors).
 */
#ifndef __MOCK_ENV_H__
#define __MOCK_ENV_H__

#include <rtthread.h>
#include <rtdevice.h>
#include <stm32l4xx.h>

#define MOCK_SPI_MAX_XFER  512
#define MOCK_SPI_MAX_BYTES (256 * 1024)
#define MOCK_PIN_MAX_EVENT 512
#define MOCK_HAL_MAX_CALL  256

/* one SPI transfer, tagged with the LCD data/command line state */
struct mock_spi_xfer
{
    int         dc;     /* value of the last pin written before the transfer,
                         * which for the LCD driver is the DC line state */
    rt_size_t   length;
    rt_size_t   offset; /* offset of the payload in mock_spi_bytes */
};

struct mock_pin_event
{
    rt_base_t pin;
    rt_base_t value;
};

struct mock_gpio_init_call
{
    GPIO_TypeDef    *port;
    GPIO_InitTypeDef init;
};

struct mock_gpio_write_call
{
    GPIO_TypeDef *port;
    uint16_t      pin;
    GPIO_PinState state;
};

struct mock_tim_call
{
    const char        *name;
    TIM_HandleTypeDef *htim;
    uint32_t           arg;
};

/* --- SPI ---------------------------------------------------------------- */
extern struct mock_spi_xfer mock_spi_xfers[MOCK_SPI_MAX_XFER];
extern unsigned int         mock_spi_xfer_count;
extern rt_uint8_t           mock_spi_bytes[MOCK_SPI_MAX_BYTES];
extern rt_size_t            mock_spi_byte_count;
extern struct rt_spi_configuration mock_spi_config;
extern unsigned int         mock_spi_configure_count;
extern int                  mock_spi_send_fail; /* let every rt_spi_send() report 0 bytes */

/* --- pin -------------------------------------------------------------- */
extern struct mock_pin_event mock_pin_writes[MOCK_PIN_MAX_EVENT];
extern unsigned int          mock_pin_write_count;
extern struct mock_pin_event mock_pin_modes[MOCK_PIN_MAX_EVENT];
extern unsigned int          mock_pin_mode_count;
extern const char           *mock_registered_pin_device;

/* --- HAL gpio --------------------------------------------------------- */
extern struct mock_gpio_init_call  mock_gpio_inits[MOCK_HAL_MAX_CALL];
extern unsigned int                mock_gpio_init_count;
extern struct mock_gpio_write_call mock_gpio_writes[MOCK_HAL_MAX_CALL];
extern unsigned int                mock_gpio_write_count;
extern GPIO_TypeDef               *mock_gpio_deinit_port;
extern uint16_t                    mock_gpio_deinit_pin;
extern unsigned int                mock_gpio_deinit_count;
extern GPIO_PinState               mock_gpio_read_value;

/* --- HAL nvic --------------------------------------------------------- */
extern IRQn_Type   mock_nvic_enabled_irq;
extern unsigned int mock_nvic_enable_count;
extern IRQn_Type   mock_nvic_disabled_irq;
extern unsigned int mock_nvic_disable_count;
extern uint32_t     mock_nvic_priority;

/* --- HAL tim ---------------------------------------------------------- */
extern struct mock_tim_call mock_tim_calls[MOCK_HAL_MAX_CALL];
extern unsigned int         mock_tim_call_count;
extern HAL_StatusTypeDef    mock_tim_status; /* return value of every HAL_TIM_* */
extern unsigned int         mock_tim_fail_call; /* 1 based HAL_TIM_* call that fails, 0 for none */

/* --- clocks ----------------------------------------------------------- */
extern uint32_t mock_pclk1_freq;
extern uint32_t mock_pclk2_freq;

/* --- heap ------------------------------------------------------------- */
extern int          mock_malloc_fail;     /* when set, rt_malloc/rt_calloc return NULL */
extern unsigned int mock_malloc_count;
extern unsigned int mock_free_count;

/* --- misc ------------------------------------------------------------- */
extern unsigned int mock_log_error_count;
extern unsigned int mock_assert_fail_count;
extern unsigned int mock_delay_total_ms;
extern struct rt_spi_device mock_spi_device;

void mock_reset(void);

/* helpers for reading back recorded SPI traffic */
const rt_uint8_t *mock_spi_xfer_data(unsigned int index);
rt_size_t         mock_spi_total_bytes(void);

#endif /* __MOCK_ENV_H__ */
