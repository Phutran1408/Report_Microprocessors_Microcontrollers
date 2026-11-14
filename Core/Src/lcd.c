/**
  ******************************************************************************
  * @file           : Src/lcd.c
  * @brief          : Implementation of I2C LCD Driver via PCF8574
  *                   (Step 5 - Ngan's Task)
  ******************************************************************************
  */

#include "lcd.h"

#define LCD_PIN_RS    (1 << 0)
#define LCD_PIN_RW    (1 << 1)
#define LCD_PIN_EN    (1 << 2)
#define LCD_PIN_BL    (1 << 3)

static I2C_HandleTypeDef *p_lcd_i2c = NULL;
static uint16_t lcd_i2c_hal_addr = (LCD_ADDR_DEFAULT_1 << 1);
static uint8_t lcd_backlight_val = LCD_BACKLIGHT_ON;
static uint8_t lcd_ready = 0;

static void lcd_delay_us(uint32_t us)
{
    /* Approximate delay for 64MHz SYSCLK */
    uint32_t count = us * 8;
    while (count--)
    {
        __NOP();
    }
}

static void lcd_write_nibble(uint8_t nibble, uint8_t rs)
{
    if (p_lcd_i2c == NULL) return;

    uint8_t data = (nibble & 0xF0) | lcd_backlight_val;
    if (rs)
    {
        data |= LCD_PIN_RS;
    }

    uint8_t data_en = data | LCD_PIN_EN;

    HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, &data_en, 1, 50);
    lcd_delay_us(50);
    HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, &data, 1, 50);
    lcd_delay_us(50);
}

void lcd_send_cmd(uint8_t cmd)
{
    if (!lcd_ready || p_lcd_i2c == NULL) return;

    lcd_write_nibble(cmd & 0xF0, 0);
    lcd_write_nibble((cmd << 4) & 0xF0, 0);

    if (cmd == LCD_CMD_CLEAR_DISPLAY || cmd == LCD_CMD_RETURN_HOME)
    {
        HAL_Delay(2);
    }
    else
    {
        lcd_delay_us(50);
    }
}

void lcd_send_data(uint8_t data)
{
    if (!lcd_ready || p_lcd_i2c == NULL) return;

    lcd_write_nibble(data & 0xF0, 1);
    lcd_write_nibble((data << 4) & 0xF0, 1);
    lcd_delay_us(50);
}

uint8_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    if (hi2c == NULL) return 0;
    p_lcd_i2c = hi2c;
    lcd_i2c_hal_addr = (uint16_t)(addr_7bit << 1);

    /* Verify if LCD is physically present on I2C bus */
    if (HAL_I2C_IsDeviceReady(p_lcd_i2c, lcd_i2c_hal_addr, 2, 20) != HAL_OK)
    {
        lcd_ready = 0;
        return 0;
    }

    /* Wait > 50ms after VDD rises to 4.5V */
    HAL_Delay(50);

    /* Initial 8-bit mode wake-up sequence */
    lcd_write_nibble(0x30, 0);
    HAL_Delay(5);
    lcd_write_nibble(0x30, 0);
    HAL_Delay(1);
    lcd_write_nibble(0x30, 0);
    HAL_Delay(1);

    /* Switch to 4-bit mode */
    lcd_write_nibble(0x20, 0);
    HAL_Delay(1);

    lcd_ready = 1;

    /* Function set: 4-bit mode, 2 lines, 5x8 font */
    lcd_send_cmd(LCD_CMD_FUNCTION_SET | LCD_FLAG_4BIT_MODE | LCD_FLAG_2_LINE | LCD_FLAG_5x8_DOTS);

    /* Display control: Display ON, cursor OFF, blink OFF */
    lcd_send_cmd(LCD_CMD_DISPLAY_CONTROL | LCD_FLAG_DISPLAY_ON | LCD_FLAG_CURSOR_OFF | LCD_FLAG_BLINK_OFF);

    /* Clear display */
    lcd_clear();

    /* Entry mode set: Increment cursor automatically */
    lcd_send_cmd(LCD_CMD_ENTRY_MODE_SET | LCD_FLAG_ENTRY_LEFT | LCD_FLAG_ENTRY_SHIFT_DECREMENT);

    return 1;
}

void lcd_clear(void)
{
    lcd_send_cmd(LCD_CMD_CLEAR_DISPLAY);
    HAL_Delay(2);
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    if (col > 15) col = 15;
    uint8_t addr = (row == 0) ? (0x00 + col) : (0x40 + col);
    lcd_send_cmd(LCD_CMD_SET_DDRAM_ADDR | addr);
}

void lcd_print_string(const char *str)
{
    if (str == NULL) return;
    while (*str)
    {
        lcd_send_data((uint8_t)*str++);
    }
}

void lcd_print_number(int32_t num)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%ld", (long)num);
    lcd_print_string(buf);
}

void lcd_print_float(float num, uint8_t decimals)
{
    char buf[16];
    char fmt[8];
    snprintf(fmt, sizeof(fmt), "%%.%df", decimals);
    snprintf(buf, sizeof(buf), fmt, num);
    lcd_print_string(buf);
}

void lcd_set_backlight(uint8_t state)
{
    lcd_backlight_val = state ? LCD_BACKLIGHT_ON : LCD_BACKLIGHT_OFF;
    if (lcd_ready && p_lcd_i2c != NULL)
    {
        uint8_t data = lcd_backlight_val;
        HAL_I2C_Master_Transmit(p_lcd_i2c, lcd_i2c_hal_addr, &data, 1, 50);
    }
}

uint8_t lcd_is_connected(void)
{
    return lcd_ready;
}
