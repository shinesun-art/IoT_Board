# Host unit tests for the BSP drivers in drivers/.
#
#   make          build and run the tests
#   make coverage run the tests and print the gcov line coverage of the drivers
#   make clean    remove the build output
#
# The drivers are compiled for the host against the mock RT-Thread / STM32 HAL
# headers in mocks/, so no board and no cross compiler are needed.

CC      ?= gcc
BUILD   := build
CFLAGS  := -std=gnu99 -g -O0 -Wall -Wno-unused-function -Wno-unused-variable \
           -I. -Imocks -I../drivers --coverage
LDFLAGS := --coverage

SRCS := test_main.c \
        test_framework.c \
        test_drv_lcd.c \
        test_drv_pwm.c \
        test_drv_gpio.c \
        mocks/mock_env.c

OBJS   := $(addprefix $(BUILD)/,$(SRCS:.c=.o))
TARGET := $(BUILD)/run_tests

COVERED := drv_lcd drv_pwm drv_gpio

.PHONY: all test coverage clean

all: test

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	@find $(BUILD) -name '*.gcda' -delete

test: $(TARGET)
	./$(TARGET)

coverage: test
	@echo "coverage of the drivers under test:"
	@gcov -o $(BUILD) $(BUILD)/*.gcda > $(BUILD)/gcov.log 2>&1
	@for name in $(COVERED); do \
	    grep -A1 "File '.*$$name.c'" $(BUILD)/gcov.log | tr '\n' ' ' | \
	    sed "s|.*File '\(.*\)' *Lines executed:\([0-9.]*\)% of \([0-9]*\).*|  \2% of \3 lines  \1|"; \
	    echo; \
	done
	@rm -f *.gcov

clean:
	rm -rf $(BUILD) *.gcov
