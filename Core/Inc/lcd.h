/**
  ******************************************************************************
  * @file           : Inc/lcd.h
  * @brief          : Header for I2C LCD 1602 Driver (PCF8574 0x27/0x3F & Grove 0x3E)
  *                   (Step 5 - Ngan's Task, Zero HAL_Delay)
  ******************************************************************************
  */

#ifndef __LCD_H
#define __LCD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

#define LCD_ADDR_OHSTEM                0x21U
#define LCD_ADDR_DEFAULT_1             0x27U
#define LCD_ADDR_DEFAULT_2             0x3FU
#define LCD_ADDR_GROVE_AIP31068        0x3EU
#define LCD_COLS                       16U
#define LCD_ROWS                       2U

/* HD44780 / AIP31068 Commands */
#define LCD_CMD_CLEAR_DISPLAY          0x01U
#define LCD_CMD_RETURN_HOME            0x02U
#define LCD_CMD_ENTRY_MODE_SET         0x04U
#define LCD_CMD_DISPLAY_CONTROL        0x08U
#define LCD_CMD_CURSOR_SHIFT           0x10U
#define LCD_CMD_FUNCTION_SET           0x20U
#define LCD_CMD_SET_CGRAM_ADDR         0x40U
#define LCD_CMD_SET_DDRAM_ADDR         0x80U

/* Control flags */
#define LCD_FLAG_DISPLAY_ON            0x04U
#define LCD_FLAG_DISPLAY_OFF           0x00U
#define LCD_FLAG_CURSOR_ON             0x02U
#define LCD_FLAG_CURSOR_OFF            0x00U
#define LCD_FLAG_BLINK_ON              0x01U
#define LCD_FLAG_BLINK_OFF             0x00U

#define LCD_FLAG_ENTRY_LEFT            0x02U
#define LCD_FLAG_ENTRY_SHIFT_DECREMENT 0x00U

#define LCD_FLAG_4BIT_MODE             0x00U
#define LCD_FLAG_8BIT_MODE             0x10U
#define LCD_FLAG_2_LINE                0x08U
#define LCD_FLAG_5x8_DOTS              0x00U

#define LCD_BACKLIGHT_ON               0x08U
#define LCD_BACKLIGHT_OFF              0x00U

/**
  * @brief  Initialize 16x2 I2C LCD (supports PCF8574 0x27/0x3F and Grove 0x3E).
  *         Pass addr_7bit = 0 to auto-detect on the I2C bus.
  * @param  hi2c: Pointer to I2C handle
  * @param  addr_7bit: 7-bit I2C address (0x27, 0x3F, 0x3E, or 0 for auto-detect)
  * @return 1 on success, 0 if no LCD responds
  */
uint8_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

/**
  * @brief  Clear entire display and return cursor to (0, 0).
  */
void lcd_clear(void);

/**
  * @brief  Set cursor position (row: 0..1, col: 0..15).
  */
void lcd_set_cursor(uint8_t row, uint8_t col);

/**
  * @brief  Print null-terminated string at current cursor.
  */
void lcd_print_string(const char *str);

/**
  * @brief  Write a full 16-char line on row (0 or 1), padding trailing spaces
  *         to avoid flickering from lcd_clear().
  */
void lcd_print_line(uint8_t row, const char *str);

/**
  * @brief  Print signed 32-bit integer at current cursor.
  */
void lcd_print_number(int32_t num);

/**
  * @brief  Print floating-point value without requiring linker -u _printf_float.
  * @param  num: Float value
  * @param  decimals: Number of fractional digits (0..3)
  */
void lcd_print_float(float num, uint8_t decimals);

/**
  * @brief  Send raw HD44780 command byte.
  */
void lcd_send_cmd(uint8_t cmd);

/**
  * @brief  Send single ASCII character byte.
  */
void lcd_send_data(uint8_t data);

/**
  * @brief  Control LCD backlight (PCF8574 / Grove RGB).
  */
void lcd_set_backlight(uint8_t state);

/**
  * @brief  Query LCD connection state (1 = initialized & ready, 0 = disconnected).
  */
uint8_t lcd_is_connected(void);

/**
  * @brief  Get active 7-bit I2C address of the connected LCD.
  */
uint8_t lcd_get_address(void);

#ifdef __cplusplus
}
#endif

#endif /* __LCD_H */
