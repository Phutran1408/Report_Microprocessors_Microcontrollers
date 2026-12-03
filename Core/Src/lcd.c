/**
  ******************************************************************************
  * @file           : Src/lcd.c
  * @brief          : Implementation of 16x2 I2C LCD Driver (Step 5 - Ngan's Task)
  *                   Supports PCF8574 (0x27, 0x3F) and Grove I2C LCD (0x3E).
  *                   Zero HAL_Delay, flicker-free line updates, integer-based
  *                   float formatter (works without -u _printf_float).
  ******************************************************************************
  */

#include "lcd.h"
#include "i2c_scan.h"
#include <stdio.h>

#define LCD_PIN_RS    (1U << 0)
#define LCD_PIN_RW    (1U << 1)
#define LCD_PIN_EN    (1U << 2)
#define LCD_PIN_BL    (1U << 3)

static I2C_HandleTypeDef *p_lcd_i2c = NULL;
static uint8_t lcd_addr_7bit = LCD_ADDR_DEFAULT_1;
static uint16_t lcd_i2c_hal_addr = (uint16_t)(LCD_ADDR_DEFAULT_1 << 1);
static uint8_t lcd_backlight_val = LCD_BACKLIGHT_ON;
static uint8_t lcd_ready = 0U;
static uint8_t lcd_is_grove_aip = 0U; /* 1 if 0x3E native I2C controller, 0 if PCF8574 */

/* Cycle-based microsecond wait scaled to SystemCoreClock (8MHz..72MHz, NO HAL_Delay) */
static void lcd_delay_us(uint32_t us)
{
    uint32_t loops = us * ((SystemCoreClock / 4000000U) + 2U);
    while (loops-- > 0U)
    {
        __NOP();
    }
}

static void lcd_write_nibble_pcf8574(uint8_t nibble, uint8_t rs)
{
    if (p_lcd_i2c == NULL)
    {
        return;
    }

    uint8_t data = (nibble & 0xF0U) | lcd_backlight_val | ((rs != 0U) ? LCD_PIN_RS : 0U);
    uint8_t seq[2] = { (uint8_t)(data | LCD_PIN_EN), data };
    if (HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, seq, 2U, 50U) != HAL_OK)
    {
        I2C_Bus_Recover(p_lcd_i2c);
    }
    lcd_delay_us(60U);
}

static void lcd_write_byte_pcf8574(uint8_t val, uint8_t rs)
{
    if (p_lcd_i2c == NULL)
    {
        return;
    }

    uint8_t upper = val & 0xF0U;
    uint8_t lower = (uint8_t)((val << 4) & 0xF0U);
    uint8_t ctrl  = lcd_backlight_val | ((rs != 0U) ? LCD_PIN_RS : 0U);
    uint8_t data_t[4] = {
        (uint8_t)(upper | ctrl | LCD_PIN_EN),
        (uint8_t)(upper | ctrl),
        (uint8_t)(lower | ctrl | LCD_PIN_EN),
        (uint8_t)(lower | ctrl)
    };

    if (HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, data_t, 4U, 50U) != HAL_OK)
    {
        I2C_Bus_Recover(p_lcd_i2c);
    }
    lcd_delay_us(60U);
}

void lcd_send_cmd(uint8_t cmd)
{
    if (!lcd_ready || p_lcd_i2c == NULL)
    {
        return;
    }

    if (lcd_is_grove_aip)
    {
        uint8_t pkt[2] = { 0x80U, cmd };
        (void)HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, pkt, 2U, 25U);
    }
    else
    {
        lcd_write_byte_pcf8574(cmd, 0U);
    }

    if (cmd == LCD_CMD_CLEAR_DISPLAY || cmd == LCD_CMD_RETURN_HOME)
    {
        lcd_delay_us(2500U); /* HD44780 Clear/Home requires >= 1.52ms */
    }
    else
    {
        lcd_delay_us(60U);
    }
}

void lcd_send_data(uint8_t data)
{
    if (!lcd_ready || p_lcd_i2c == NULL)
    {
        return;
    }

    if (lcd_is_grove_aip)
    {
        uint8_t pkt[2] = { 0x40U, data };
        (void)HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, pkt, 2U, 25U);
        lcd_delay_us(50U);
    }
    else
    {
        lcd_write_byte_pcf8574(data, 1U);
    }
}

uint8_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    if (hi2c == NULL)
    {
        lcd_ready = 0U;
        return 0U;
    }
    p_lcd_i2c = hi2c;

    /* Verify requested address or auto-detect 0x27 / 0x3F / 0x3E */
    uint8_t detected_addr = 0U;
    if (addr_7bit != 0U && I2C_Scan_IsDevicePresent(hi2c, addr_7bit))
    {
        detected_addr = addr_7bit;
    }
    else
    {
        detected_addr = I2C_Scan_GetLCDAddress(hi2c);
    }

    if (detected_addr == 0U)
    {
        lcd_ready = 0U;
        return 0U;
    }

    lcd_addr_7bit = detected_addr;
    lcd_i2c_hal_addr = (uint16_t)(detected_addr << 1);
    lcd_is_grove_aip = (detected_addr == LCD_ADDR_GROVE_AIP31068) ? 1U : 0U;

    /* Wait > 50ms after VDD rises */
    lcd_delay_us(55000U);

    if (lcd_is_grove_aip)
    {
        lcd_ready = 1U;
        /* Standard Seeed Grove 16x2 LCD (AIP31068L / JHD1313M1) init sequence */
        lcd_send_cmd(LCD_CMD_FUNCTION_SET | LCD_FLAG_2_LINE | LCD_FLAG_5x8_DOTS);
        lcd_delay_us(4500U);
        lcd_send_cmd(LCD_CMD_FUNCTION_SET | LCD_FLAG_2_LINE | LCD_FLAG_5x8_DOTS);
        lcd_delay_us(150U);
        lcd_send_cmd(LCD_CMD_FUNCTION_SET | LCD_FLAG_2_LINE | LCD_FLAG_5x8_DOTS);
        lcd_delay_us(150U);
        lcd_send_cmd(LCD_CMD_DISPLAY_CONTROL | LCD_FLAG_DISPLAY_ON | LCD_FLAG_CURSOR_OFF | LCD_FLAG_BLINK_OFF);
        lcd_clear();
        lcd_send_cmd(LCD_CMD_ENTRY_MODE_SET | LCD_FLAG_ENTRY_LEFT | LCD_FLAG_ENTRY_SHIFT_DECREMENT);

        /* Wake up Grove RGB Backlight controller if present (PCA9633 @ 0x62 or SGM31323 @ 0x30) */
        if (I2C_Scan_IsDevicePresent(hi2c, 0x62U))
        {
            const uint8_t rgb_init[][2] = {
                {0x00U, 0x00U}, {0x01U, 0x00U}, {0x08U, 0xAAU},
                {0x04U, 0xFFU}, {0x03U, 0xFFU}, {0x02U, 0xFFU}
            };
            for (uint8_t i = 0U; i < 6U; i++)
            {
                (void)HAL_I2C_Master_Transmit(hi2c, (uint16_t)(0x62U << 1), (uint8_t *)rgb_init[i], 2U, 20U);
            }
        }
        else if (I2C_Scan_IsDevicePresent(hi2c, 0x30U))
        {
            const uint8_t rgb_v5[][2] = {
                {0x00U, 0x07U}, {0x04U, 0x15U},
                {0x06U, 0xFFU}, {0x07U, 0xFFU}, {0x08U, 0xFFU}
            };
            for (uint8_t i = 0U; i < 5U; i++)
            {
                (void)HAL_I2C_Master_Transmit(hi2c, (uint16_t)(0x30U << 1), (uint8_t *)rgb_v5[i], 2U, 20U);
            }
        }
    }
    else
    {
        /* Standard HD44780 4-bit initialization sequence via PCF8574 (0x21 / 0x27 / 0x3F) */
        lcd_write_nibble_pcf8574(0x30U, 0U);
        lcd_delay_us(5000U);
        lcd_write_nibble_pcf8574(0x30U, 0U);
        lcd_delay_us(1000U);
        lcd_write_nibble_pcf8574(0x30U, 0U);
        lcd_delay_us(5000U);

        /* Switch to 4-bit interface */
        lcd_write_nibble_pcf8574(0x20U, 0U);
        lcd_delay_us(5000U);

        lcd_ready = 1U;

        lcd_send_cmd(0x28U); /* Function set: 4-bit, 2 lines, 5x8 dots */
        lcd_delay_us(1000U);
        lcd_send_cmd(0x08U); /* Display off */
        lcd_delay_us(1000U);
        lcd_clear();         /* Clear display (0x01) + 2.5ms wait */
        lcd_send_cmd(0x06U); /* Entry mode set: cursor increment, no shift */
        lcd_delay_us(1000U);
        lcd_send_cmd(0x0CU); /* Display ON, cursor OFF, blink OFF */
        lcd_delay_us(1000U);
    }

    return 1U;
}

void lcd_clear(void)
{
    lcd_send_cmd(LCD_CMD_CLEAR_DISPLAY);
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    if (col >= LCD_COLS)
    {
        col = LCD_COLS - 1U;
    }
    uint8_t addr = (row == 0U) ? (0x00U + col) : (0x40U + col);
    lcd_send_cmd((uint8_t)(LCD_CMD_SET_DDRAM_ADDR | addr));
}

void lcd_print_string(const char *str)
{
    if (!lcd_ready || str == NULL)
    {
        return;
    }
    uint8_t count = 0U;
    while (*str != '\0' && count < LCD_COLS)
    {
        lcd_send_data((uint8_t)*str++);
        count++;
    }
}

void lcd_print_line(uint8_t row, const char *str)
{
    if (!lcd_ready)
    {
        return;
    }

    lcd_set_cursor(row, 0U);
    uint8_t col = 0U;
    if (str != NULL)
    {
        while (str[col] != '\0' && col < LCD_COLS)
        {
            lcd_send_data((uint8_t)str[col]);
            col++;
        }
    }
    while (col < LCD_COLS)
    {
        lcd_send_data((uint8_t)' ');
        col++;
    }
}

void lcd_print_number(int32_t num)
{
    char buf[16];
    (void)snprintf(buf, sizeof(buf), "%ld", (long)num);
    lcd_print_string(buf);
}

void lcd_print_float(float num, uint8_t decimals)
{
    if (!lcd_ready)
    {
        return;
    }

    if (decimals > 3U)
    {
        decimals = 3U;
    }

    if (num < 0.0f)
    {
        lcd_send_data((uint8_t)'-');
        num = -num;
    }

    uint32_t scale = 1U;
    for (uint8_t i = 0U; i < decimals; i++)
    {
        scale *= 10U;
    }

    uint32_t scaled = (uint32_t)(num * (float)scale + 0.5f);
    uint32_t int_part = scaled / scale;
    uint32_t frac_part = scaled % scale;

    lcd_print_number((int32_t)int_part);

    if (decimals > 0U)
    {
        lcd_send_data((uint8_t)'.');
        char frac_buf[8];
        if (decimals == 1U)
        {
            (void)snprintf(frac_buf, sizeof(frac_buf), "%01lu", (unsigned long)frac_part);
        }
        else if (decimals == 2U)
        {
            (void)snprintf(frac_buf, sizeof(frac_buf), "%02lu", (unsigned long)frac_part);
        }
        else
        {
            (void)snprintf(frac_buf, sizeof(frac_buf), "%03lu", (unsigned long)frac_part);
        }
        lcd_print_string(frac_buf);
    }
}

void lcd_set_backlight(uint8_t state)
{
    lcd_backlight_val = (state != 0U) ? LCD_BACKLIGHT_ON : LCD_BACKLIGHT_OFF;
    if (lcd_ready && !lcd_is_grove_aip && p_lcd_i2c != NULL)
    {
        uint8_t data = lcd_backlight_val;
        (void)HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, &data, 1U, 20U);
    }
}

uint8_t lcd_is_connected(void)
{
    return lcd_ready;
}

uint8_t lcd_get_address(void)
{
    return lcd_addr_7bit;
}
