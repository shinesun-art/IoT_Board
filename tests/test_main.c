#include <stdio.h>

#include "test_framework.h"

int main(void)
{
    printf("drv_lcd\n");
    test_drv_lcd_suite();
    printf("drv_pwm\n");
    test_drv_pwm_suite();
    printf("drv_gpio\n");
    test_drv_gpio_suite();

    return test_report();
}
