# Host unit tests for the BSP drivers

These tests run the drivers in `drivers/` on the build host, so no board and no
cross compiler are needed. The RT-Thread kernel/device APIs and the STM32L4 HAL
are replaced by the mocks in `mocks/`, which record what a driver does (SPI
transfers, pin writes, GPIO/NVIC/timer HAL calls, allocations, delays) so the
tests can assert on it. The drivers themselves are compiled unmodified.

## Running

```
cd tests
make            # build and run the tests
make coverage   # run the tests and report gcov line coverage of the drivers
make clean
```

`make coverage` prints, for example:

```
coverage of the drivers under test:
  100.00% of 369 lines  ../drivers/drv_lcd.c
  100.00% of 141 lines  ../drivers/drv_pwm.c
  97.49% of 199 lines  ../drivers/drv_gpio.c
```

The five lines that are not covered in `drv_gpio.c` are defensive `RT_ENOSYS`
returns that cannot be reached through the public pin API: every entry of the
`pins` table has a valid one-hot pin mask, so `bit2bitno()` and
`get_pin_irq_map()` never fail for a pin that `get_pin()` accepted.

## Layout

| File | Contents |
| --- | --- |
| `test_framework.[ch]` | tiny assertion/reporting runner (`RUN_TEST`, `ASSERT_EQ`, `ASSERT_TRUE`) |
| `mocks/` | host replacements for `rtthread.h`, `rtdevice.h`, `rthw.h`, `rtdbg.h`, `board.h` and the STM32L4 HAL |
| `mocks/mock_env.[ch]` | the recording mock implementations and `mock_reset()` |
| `test_drv_lcd.c` | LCD driver: commands, drawing, fills, text, images, sleep/power, init |
| `test_drv_pwm.c` | PWM driver: period/pulse conversion, get/set/enable/disable, timer setup |
| `test_drv_gpio.c` | pin driver: pin table, modes, read/write, EXTI attach/enable/dispatch |

## Adding a test for another driver

1. Create `test_drv_<name>.c`, include `test_framework.h` and then the driver
   itself (`#include "../drivers/drv_<name>.c"`) so that static functions can be
   tested directly.
2. Add any missing mock API to `mocks/` — record the calls in `mock_env.c` and
   reset the new state in `mock_reset()`.
3. Write `static void test_...(void)` cases, list them with `RUN_TEST()` in a
   `test_drv_<name>_suite()` function, call that suite from `test_main.c` and add
   the new file to `SRCS` in the `Makefile`.

Every test case starts from a clean mock state: `RUN_TEST()` calls
`mock_reset()` before the case body.
