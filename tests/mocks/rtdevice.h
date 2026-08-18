/*
 * Host test mock of the RT-Thread device drivers API (pin / spi / pwm).
 *
 * The structures mirror the pin, spi and pwm headers of
 * rt-thread/components/drivers/include so that the BSP drivers compile
 * unmodified against them.
 */
#ifndef __MOCK_RTDEVICE_H__
#define __MOCK_RTDEVICE_H__

#include <rtthread.h>

/* ---------------------------------------------------------------- pin ----- */

#define PIN_LOW                 0x00
#define PIN_HIGH                0x01

#define PIN_MODE_OUTPUT         0x00
#define PIN_MODE_INPUT          0x01
#define PIN_MODE_INPUT_PULLUP   0x02
#define PIN_MODE_INPUT_PULLDOWN 0x03
#define PIN_MODE_OUTPUT_OD      0x04

#define PIN_IRQ_MODE_RISING         0x00
#define PIN_IRQ_MODE_FALLING        0x01
#define PIN_IRQ_MODE_RISING_FALLING 0x02
#define PIN_IRQ_MODE_HIGH_LEVEL     0x03
#define PIN_IRQ_MODE_LOW_LEVEL      0x04

#define PIN_IRQ_DISABLE 0x00
#define PIN_IRQ_ENABLE  0x01

#define PIN_IRQ_PIN_NONE -1

struct rt_pin_irq_hdr
{
    rt_int16_t  pin;
    rt_uint16_t mode;
    void (*hdr)(void *args);
    void *args;
};

struct rt_pin_ops
{
    void (*pin_mode)(struct rt_device *device, rt_base_t pin, rt_base_t mode);
    void (*pin_write)(struct rt_device *device, rt_base_t pin, rt_base_t value);
    int (*pin_read)(struct rt_device *device, rt_base_t pin);
    rt_err_t (*pin_attach_irq)(struct rt_device *device, rt_int32_t pin,
                               rt_uint32_t mode, void (*hdr)(void *args), void *args);
    rt_err_t (*pin_detach_irq)(struct rt_device *device, rt_int32_t pin);
    rt_err_t (*pin_irq_enable)(struct rt_device *device, rt_base_t pin, rt_uint32_t enabled);
};

int rt_device_pin_register(const char *name, const struct rt_pin_ops *ops, void *user_data);

void rt_pin_mode(rt_base_t pin, rt_base_t mode);
void rt_pin_write(rt_base_t pin, rt_base_t value);
int  rt_pin_read(rt_base_t pin);

/* ---------------------------------------------------------------- spi ----- */

#define RT_SPI_CPHA (1 << 0)
#define RT_SPI_CPOL (1 << 1)
#define RT_SPI_LSB  (0 << 2)
#define RT_SPI_MSB  (1 << 2)
#define RT_SPI_MASTER (0 << 3)
#define RT_SPI_SLAVE  (1 << 3)

#define RT_SPI_MODE_0 (0 | 0)
#define RT_SPI_MODE_1 (0 | RT_SPI_CPHA)
#define RT_SPI_MODE_2 (RT_SPI_CPOL | 0)
#define RT_SPI_MODE_3 (RT_SPI_CPOL | RT_SPI_CPHA)

struct rt_spi_configuration
{
    rt_uint8_t  mode;
    rt_uint8_t  data_width;
    rt_uint16_t reserved;
    rt_uint32_t max_hz;
};

struct rt_spi_bus
{
    struct rt_device parent;
    const struct rt_spi_ops *ops;
    struct rt_spi_device *owner;
};

struct rt_spi_message
{
    const void *send_buf;
    void *recv_buf;
    rt_size_t length;
    struct rt_spi_message *next;
    unsigned cs_take : 1;
    unsigned cs_release : 1;
};

struct rt_spi_device
{
    struct rt_device parent;
    struct rt_spi_bus *bus;
    struct rt_spi_configuration config;
    void *user_data;
};

struct rt_spi_ops
{
    rt_err_t (*configure)(struct rt_spi_device *device, struct rt_spi_configuration *configuration);
    rt_uint32_t (*xfer)(struct rt_spi_device *device, struct rt_spi_message *message);
};

rt_err_t  rt_spi_configure(struct rt_spi_device *device, struct rt_spi_configuration *cfg);
rt_size_t rt_spi_send(struct rt_spi_device *device, const void *send_buf, rt_size_t length);

/* ---------------------------------------------------------------- pwm ----- */

#define PWM_CMD_ENABLE  (128 + 0)
#define PWM_CMD_DISABLE (128 + 1)
#define PWM_CMD_SET     (128 + 2)
#define PWM_CMD_GET     (128 + 3)

struct rt_pwm_configuration
{
    rt_uint32_t channel;
    rt_uint32_t period;
    rt_uint32_t pulse;
};

struct rt_device_pwm;
struct rt_pwm_ops
{
    rt_err_t (*control)(struct rt_device_pwm *device, int cmd, void *arg);
};

struct rt_device_pwm
{
    struct rt_device parent;
    const struct rt_pwm_ops *ops;
};

rt_err_t rt_device_pwm_register(struct rt_device_pwm *device, const char *name,
                                const struct rt_pwm_ops *ops, const void *user_data);

#endif /* __MOCK_RTDEVICE_H__ */
