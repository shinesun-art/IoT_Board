/*
 * Unit tests for drivers/drv_lcd.c.
 *
 * The driver is compiled into this translation unit so that its static
 * helpers can be exercised directly, and it talks to the SPI/pin mocks which
 * record every byte and every data/command line change.
 */
#include "test_framework.h"

#include "../drivers/drv_lcd.c"

#define ADDRESS_SET_XFERS 11 /* 3 commands + 8 coordinate bytes */

static void lcd_bind_spi(void)
{
    rt_hw_lcd_config();
    mock_reset();
}

/* one byte transferred with the given data/command line state */
static void expect_byte(unsigned int index, int dc, rt_uint8_t value)
{
    const rt_uint8_t *data = mock_spi_xfer_data(index);

    ASSERT_EQ(1, mock_spi_xfers[index].length);
    ASSERT_EQ(dc, mock_spi_xfers[index].dc);
    ASSERT_TRUE(data != RT_NULL && data[0] == value);
}

static void test_config_sets_up_the_spi_bus(void)
{
    ASSERT_EQ(RT_EOK, rt_hw_lcd_config());

    ASSERT_EQ(1, mock_spi_configure_count);
    ASSERT_EQ(8, mock_spi_config.data_width);
    ASSERT_EQ(RT_SPI_MASTER | RT_SPI_MODE_0 | RT_SPI_MSB, mock_spi_config.mode);
    ASSERT_EQ(42 * 1000 * 1000, mock_spi_config.max_hz);
}

static void test_set_color_updates_the_colors(void)
{
    lcd_set_color(RED, BLUE);

    ASSERT_EQ(RED, BACK_COLOR);
    ASSERT_EQ(BLUE, FORE_COLOR);

    lcd_set_color(WHITE, BLACK);
}

static void test_address_set_sends_the_window(void)
{
    lcd_bind_spi();

    lcd_address_set(0x0102, 0x0304, 0x0506, 0x0708);

    ASSERT_EQ(ADDRESS_SET_XFERS, mock_spi_xfer_count);
    /* column address */
    expect_byte(0, PIN_LOW, 0x2a);
    expect_byte(1, PIN_HIGH, 0x01);
    expect_byte(2, PIN_HIGH, 0x02);
    expect_byte(3, PIN_HIGH, 0x05);
    expect_byte(4, PIN_HIGH, 0x06);
    /* row address */
    expect_byte(5, PIN_LOW, 0x2b);
    expect_byte(6, PIN_HIGH, 0x03);
    expect_byte(7, PIN_HIGH, 0x04);
    expect_byte(8, PIN_HIGH, 0x07);
    expect_byte(9, PIN_HIGH, 0x08);
    /* memory write */
    expect_byte(10, PIN_LOW, 0x2C);
}

static void test_draw_point_uses_the_fore_color(void)
{
    lcd_bind_spi();
    lcd_set_color(WHITE, BLACK);

    lcd_draw_point(3, 7);

    ASSERT_EQ(ADDRESS_SET_XFERS + 1, mock_spi_xfer_count);
    /* the window is a single pixel */
    expect_byte(2, PIN_HIGH, 3);
    expect_byte(4, PIN_HIGH, 3);
    expect_byte(7, PIN_HIGH, 7);
    expect_byte(9, PIN_HIGH, 7);
    /* the colour is sent as a big endian half word */
    ASSERT_EQ(2, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    ASSERT_EQ(PIN_HIGH, mock_spi_xfers[ADDRESS_SET_XFERS].dc);
    ASSERT_EQ(BLACK >> 8, mock_spi_xfer_data(ADDRESS_SET_XFERS)[0]);
    ASSERT_EQ(BLACK & 0xff, mock_spi_xfer_data(ADDRESS_SET_XFERS)[1]);
}

static void test_draw_point_color_overrides_the_fore_color(void)
{
    lcd_bind_spi();

    lcd_draw_point_color(1, 2, RED);

    ASSERT_EQ(RED >> 8, mock_spi_xfer_data(ADDRESS_SET_XFERS)[0]);
    ASSERT_EQ(RED & 0xff, mock_spi_xfer_data(ADDRESS_SET_XFERS)[1]);
}

static void test_clear_fills_the_screen_in_20_bursts(void)
{
    unsigned int i;

    lcd_bind_spi();

    lcd_clear(RED);

    /* the whole frame buffer is pushed as 20 chunks of LCD_CLEAR_SEND_NUMBER */
    ASSERT_EQ(ADDRESS_SET_XFERS + 20, mock_spi_xfer_count);
    ASSERT_EQ(LCD_W * LCD_H * 2, mock_spi_total_bytes() - ADDRESS_SET_XFERS);
    for (i = ADDRESS_SET_XFERS; i < mock_spi_xfer_count; i++)
    {
        ASSERT_EQ(LCD_CLEAR_SEND_NUMBER, mock_spi_xfers[i].length);
        ASSERT_EQ(PIN_HIGH, mock_spi_xfers[i].dc);
    }
    ASSERT_EQ(RED >> 8, mock_spi_xfer_data(ADDRESS_SET_XFERS)[0]);
    ASSERT_EQ(RED & 0xff, mock_spi_xfer_data(ADDRESS_SET_XFERS)[1]);
    /* the burst buffer is released again */
    ASSERT_EQ(1, mock_free_count);

    /* the address window covers the whole panel */
    expect_byte(4, PIN_HIGH, LCD_W - 1);
    expect_byte(9, PIN_HIGH, LCD_H - 1);
}

static void test_clear_falls_back_to_single_pixels_without_memory(void)
{
    lcd_bind_spi();
    mock_malloc_fail = 1;

    lcd_clear(RED);

    /* one half word per pixel */
    ASSERT_EQ(ADDRESS_SET_XFERS + LCD_W * LCD_H, mock_spi_xfer_count);
    ASSERT_EQ(0, mock_free_count);
}

static void test_fill_sends_a_single_burst_for_a_small_area(void)
{
    lcd_bind_spi();

    lcd_fill(0, 0, 10, 10, RED);

    ASSERT_EQ(ADDRESS_SET_XFERS + 1, mock_spi_xfer_count);
    ASSERT_EQ(10 * 10 * 2, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    ASSERT_EQ(PIN_HIGH, mock_spi_xfers[ADDRESS_SET_XFERS].dc);
}

static void test_fill_splits_a_large_area_into_chunks(void)
{
    lcd_bind_spi();

    lcd_fill(0, 0, 100, 100, RED);

    /* 20000 bytes = 3 full bursts plus a 2720 byte remainder */
    ASSERT_EQ(ADDRESS_SET_XFERS + 4, mock_spi_xfer_count);
    ASSERT_EQ(LCD_CLEAR_SEND_NUMBER, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    ASSERT_EQ(LCD_CLEAR_SEND_NUMBER, mock_spi_xfers[ADDRESS_SET_XFERS + 1].length);
    ASSERT_EQ(LCD_CLEAR_SEND_NUMBER, mock_spi_xfers[ADDRESS_SET_XFERS + 2].length);
    ASSERT_EQ(100 * 100 * 2 - 3 * LCD_CLEAR_SEND_NUMBER,
              mock_spi_xfers[ADDRESS_SET_XFERS + 3].length);
}

static void test_fill_falls_back_to_single_pixels_without_memory(void)
{
    lcd_bind_spi();
    mock_malloc_fail = 1;

    lcd_fill(0, 0, 2, 2, RED);

    /* the fallback fills the inclusive area pixel by pixel */
    ASSERT_EQ(ADDRESS_SET_XFERS + 9, mock_spi_xfer_count);
}

static void test_draw_line_uses_a_burst_for_a_horizontal_line(void)
{
    lcd_bind_spi();

    lcd_draw_line(0, 5, 6, 5);

    ASSERT_EQ(ADDRESS_SET_XFERS + 1, mock_spi_xfer_count);
    ASSERT_EQ(6 * 2, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    ASSERT_EQ(PIN_HIGH, mock_spi_xfers[ADDRESS_SET_XFERS].dc);
}

static void test_draw_line_walks_pixels_for_a_diagonal(void)
{
    lcd_bind_spi();

    lcd_draw_line(0, 0, 3, 3);

    /* distance + 2 points, each one an address window plus a half word */
    ASSERT_EQ(5 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
}

static void test_draw_line_walks_pixels_for_a_vertical_line(void)
{
    lcd_bind_spi();

    lcd_draw_line(2, 0, 2, 4);

    ASSERT_EQ(6 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
}

static void test_draw_line_supports_decreasing_coordinates(void)
{
    lcd_bind_spi();

    lcd_draw_line(3, 3, 0, 0);

    ASSERT_EQ(5 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
}

static void test_draw_rectangle_draws_four_edges(void)
{
    lcd_bind_spi();

    lcd_draw_rectangle(0, 0, 4, 4);

    /* two horizontal bursts and two vertical lines of 6 points each */
    ASSERT_EQ(2 * (ADDRESS_SET_XFERS + 1) + 2 * 6 * (ADDRESS_SET_XFERS + 1),
              mock_spi_xfer_count);
}

static void test_draw_circle_draws_whole_pixels(void)
{
    lcd_bind_spi();

    lcd_draw_circle(120, 120, 2);

    /* 20 points for r = 2, each one an address window plus a half word */
    ASSERT_EQ(20 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
}

static void test_show_string_rejects_an_unsupported_font_size(void)
{
    lcd_bind_spi();

    ASSERT_EQ(-RT_ERROR, lcd_show_string(0, 0, 20, "hello"));
    ASSERT_EQ(0, mock_spi_xfer_count);
    ASSERT_EQ(1, mock_log_error_count);
}

static void test_show_string_sends_one_burst_per_character(void)
{
    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 16, "%s", "AB"));

    ASSERT_EQ(2 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
    ASSERT_EQ(16 * 16, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    /* the second character is placed size / 2 pixels to the right */
    expect_byte(ADDRESS_SET_XFERS + 1 + 2, PIN_HIGH, 8);
}

static void test_show_string_supports_the_larger_fonts(void)
{
    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 24, "A"));
    ASSERT_EQ(24 * 24, mock_spi_xfers[ADDRESS_SET_XFERS].length);

    mock_reset();
    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 32, "A"));
    ASSERT_EQ(32 * 32, mock_spi_xfers[ADDRESS_SET_XFERS].length);
}

static void test_show_string_draws_characters_without_memory(void)
{
    lcd_bind_spi();
    mock_malloc_fail = 1;

    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 16, "A"));

    /* one half word per pixel of the 8x16 glyph */
    ASSERT_EQ(ADDRESS_SET_XFERS + 8 * 16, mock_spi_xfer_count);
}

static void test_show_string_draws_larger_fonts_without_memory(void)
{
    lcd_bind_spi();
    mock_malloc_fail = 1;

    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 24, "A"));
    /* one half word per pixel of the 12x24 glyph */
    ASSERT_EQ(ADDRESS_SET_XFERS + 12 * 24, mock_spi_xfer_count);

    mock_reset();
    mock_malloc_fail = 1;
    ASSERT_EQ(RT_EOK, lcd_show_string(0, 0, 32, "A"));
    ASSERT_EQ(ADDRESS_SET_XFERS + 16 * 32, mock_spi_xfer_count);
}

static void test_show_string_wraps_at_the_end_of_a_line(void)
{
    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, lcd_show_string(LCD_W - 8, 0, 16, "ab"));

    /* the second character starts on the next line */
    expect_byte(ADDRESS_SET_XFERS + 1 + 2, PIN_HIGH, 0x00);
    expect_byte(ADDRESS_SET_XFERS + 1 + 7, PIN_HIGH, 0x10);
}

static void test_show_string_clears_the_screen_at_the_bottom(void)
{
    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, lcd_show_string(0, LCD_H - 8, 16, "a"));

    /* the screen is cleared to red and the character restarts at the origin */
    ASSERT_EQ(RED >> 8, mock_spi_xfer_data(ADDRESS_SET_XFERS)[0]);
    ASSERT_EQ(LCD_CLEAR_SEND_NUMBER, mock_spi_xfers[ADDRESS_SET_XFERS].length);
    expect_byte(ADDRESS_SET_XFERS + 20 + 2, PIN_HIGH, 0x00);
}

static void test_a_short_transfer_is_reported(void)
{
    lcd_bind_spi();
    mock_spi_send_fail = 1;

    ASSERT_EQ(-RT_ERROR, lcd_write_cmd(0x2c));
    ASSERT_EQ(-RT_ERROR, lcd_write_data(0x01));
    ASSERT_EQ(-RT_ERROR, lcd_write_half_word(RED));
}

static void test_show_string_skips_characters_outside_the_panel(void)
{
    lcd_bind_spi();

    /* y leaves no room for a 16 pixel high glyph, so nothing is drawn */
    lcd_show_char(0, LCD_H - 1, 'A', 16);

    ASSERT_EQ(0, mock_spi_xfer_count);
}

static void test_show_char_reports_an_unsupported_size(void)
{
    lcd_bind_spi();

    lcd_show_char(0, 0, 'A', 12);

    ASSERT_EQ(0, mock_spi_xfer_count);
    ASSERT_EQ(1, mock_log_error_count);
}

static void test_show_num_prints_the_value(void)
{
    lcd_bind_spi();

    lcd_show_num(0, 0, 42, 2, 16);

    /* two digits, one burst each */
    ASSERT_EQ(2 * (ADDRESS_SET_XFERS + 1), mock_spi_xfer_count);
}

static void test_show_image_sends_the_pixels(void)
{
    const rt_uint8_t image[2 * 2 * 2] = {1, 2, 3, 4, 5, 6, 7, 8};

    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, lcd_show_image(0, 0, 2, 2, image));

    ASSERT_EQ(ADDRESS_SET_XFERS + 1, mock_spi_xfer_count);
    ASSERT_EQ(sizeof(image), mock_spi_xfers[ADDRESS_SET_XFERS].length);
    ASSERT_EQ(PIN_HIGH, mock_spi_xfers[ADDRESS_SET_XFERS].dc);
    ASSERT_EQ_MEM(image, mock_spi_xfer_data(ADDRESS_SET_XFERS), sizeof(image));
    /* the window ends on the last pixel of the image */
    expect_byte(4, PIN_HIGH, 1);
    expect_byte(9, PIN_HIGH, 1);
}

static void test_show_image_rejects_an_image_outside_the_panel(void)
{
    const rt_uint8_t image[2 * 2 * 2] = {0};

    lcd_bind_spi();

    ASSERT_EQ(-RT_ERROR, lcd_show_image(LCD_W - 1, 0, 2, 2, image));
    ASSERT_EQ(-RT_ERROR, lcd_show_image(0, LCD_H - 1, 2, 2, image));
    ASSERT_EQ(0, mock_spi_xfer_count);
}

static void test_display_on_off_drive_the_power_pin(void)
{
    lcd_bind_spi();

    lcd_display_on();
    lcd_display_off();

    ASSERT_EQ(2, mock_pin_write_count);
    ASSERT_EQ(GET_PIN(B, 7), mock_pin_writes[0].pin);
    ASSERT_EQ(PIN_HIGH, mock_pin_writes[0].value);
    ASSERT_EQ(GET_PIN(B, 7), mock_pin_writes[1].pin);
    ASSERT_EQ(PIN_LOW, mock_pin_writes[1].value);
}

static void test_sleep_mode_powers_the_panel_down_and_up(void)
{
    lcd_bind_spi();

    lcd_enter_sleep();

    ASSERT_EQ(PIN_LOW, mock_pin_writes[0].value);
    ASSERT_EQ(5, mock_delay_total_ms);
    expect_byte(0, PIN_LOW, 0x10);

    mock_reset();
    lcd_exit_sleep();

    ASSERT_EQ(PIN_HIGH, mock_pin_writes[0].value);
    ASSERT_EQ(125, mock_delay_total_ms);
    expect_byte(0, PIN_LOW, 0x11);
}

static void test_gpio_init_resets_the_panel(void)
{
    lcd_bind_spi();

    lcd_gpio_init();

    /* dc, res and pwr are outputs */
    ASSERT_EQ(3, mock_pin_mode_count);
    ASSERT_EQ(GET_PIN(B, 4), mock_pin_modes[0].pin);
    ASSERT_EQ(PIN_MODE_OUTPUT, mock_pin_modes[0].value);
    ASSERT_EQ(GET_PIN(B, 6), mock_pin_modes[1].pin);
    ASSERT_EQ(GET_PIN(B, 7), mock_pin_modes[2].pin);
    /* the reset line is pulsed low for at least 100ms */
    ASSERT_EQ(GET_PIN(B, 6), mock_pin_writes[1].pin);
    ASSERT_EQ(PIN_LOW, mock_pin_writes[1].value);
    ASSERT_TRUE(mock_delay_total_ms >= 100);
    ASSERT_EQ(GET_PIN(B, 6), mock_pin_writes[2].pin);
    ASSERT_EQ(PIN_HIGH, mock_pin_writes[2].value);
}

static void test_hw_init_configures_the_panel_and_turns_it_on(void)
{
    lcd_bind_spi();

    ASSERT_EQ(RT_EOK, rt_hw_lcd_init());

    /* memory data access control is the first command of the init sequence */
    expect_byte(0, PIN_LOW, 0x36);
    expect_byte(1, PIN_HIGH, 0x00);
    /* the backlight is switched on and the display on command is the last one */
    ASSERT_EQ(GET_PIN(B, 7), mock_pin_writes[mock_pin_write_count - 2].pin);
    ASSERT_EQ(PIN_HIGH, mock_pin_writes[mock_pin_write_count - 2].value);
    expect_byte(mock_spi_xfer_count - 1, PIN_LOW, 0x29);
    ASSERT_EQ(0, mock_log_error_count);
}

void test_drv_lcd_suite(void)
{
    RUN_TEST(test_config_sets_up_the_spi_bus);
    RUN_TEST(test_set_color_updates_the_colors);
    RUN_TEST(test_address_set_sends_the_window);
    RUN_TEST(test_draw_point_uses_the_fore_color);
    RUN_TEST(test_draw_point_color_overrides_the_fore_color);
    RUN_TEST(test_clear_fills_the_screen_in_20_bursts);
    RUN_TEST(test_clear_falls_back_to_single_pixels_without_memory);
    RUN_TEST(test_fill_sends_a_single_burst_for_a_small_area);
    RUN_TEST(test_fill_splits_a_large_area_into_chunks);
    RUN_TEST(test_fill_falls_back_to_single_pixels_without_memory);
    RUN_TEST(test_draw_line_uses_a_burst_for_a_horizontal_line);
    RUN_TEST(test_draw_line_walks_pixels_for_a_diagonal);
    RUN_TEST(test_draw_line_walks_pixels_for_a_vertical_line);
    RUN_TEST(test_draw_line_supports_decreasing_coordinates);
    RUN_TEST(test_draw_rectangle_draws_four_edges);
    RUN_TEST(test_draw_circle_draws_whole_pixels);
    RUN_TEST(test_show_string_rejects_an_unsupported_font_size);
    RUN_TEST(test_show_string_sends_one_burst_per_character);
    RUN_TEST(test_show_string_supports_the_larger_fonts);
    RUN_TEST(test_show_string_draws_characters_without_memory);
    RUN_TEST(test_show_string_draws_larger_fonts_without_memory);
    RUN_TEST(test_show_string_wraps_at_the_end_of_a_line);
    RUN_TEST(test_show_string_clears_the_screen_at_the_bottom);
    RUN_TEST(test_a_short_transfer_is_reported);
    RUN_TEST(test_show_string_skips_characters_outside_the_panel);
    RUN_TEST(test_show_char_reports_an_unsupported_size);
    RUN_TEST(test_show_num_prints_the_value);
    RUN_TEST(test_show_image_sends_the_pixels);
    RUN_TEST(test_show_image_rejects_an_image_outside_the_panel);
    RUN_TEST(test_display_on_off_drive_the_power_pin);
    RUN_TEST(test_sleep_mode_powers_the_panel_down_and_up);
    RUN_TEST(test_gpio_init_resets_the_panel);
    RUN_TEST(test_hw_init_configures_the_panel_and_turns_it_on);
}
