/*
 * Host test mock of drivers/board.h.
 *
 * Provides the peripheral definitions the drivers need plus the BSP feature
 * switches the tests exercise.
 */
#ifndef __MOCK_BOARD_H__
#define __MOCK_BOARD_H__

#include <rtthread.h>
#include <stm32l4xx.h>

#define HARDWARE_VERSION 0x0204U

#define BSP_USING_GPIO
#define RT_USING_PWM

#endif /* __MOCK_BOARD_H__ */
