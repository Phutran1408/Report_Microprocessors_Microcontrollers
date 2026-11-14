/**
  ******************************************************************************
  * @file           : Inc/lcd.h
  * @brief          : Header for I2C LCD 1602 Driver via PCF8574
  *                   (Step 5 - Ngan's Task)
  ******************************************************************************
  */

#ifndef __LCD_H
#define __LCD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define LCD_ADDR_DEFAULT_1    0x27
#define LCD_ADDR_DEFAULT_2    0x3F

/* LCD Commands */
#define LCD_CMD_CLEAR_DISPLAY          0x01
#define LCD_CMD_RETURN_HOME            0x02
#define LCD_CMD_ENTRY_MODE_SET         0x04
#define LCD_CMD_DISPLAY_CONTROL        0x08
#define LCD_CMD_CURSOR_SHIFT           0x10
#define LCD_CMD_FUNCTION_SET           0x20
#define LCD_CMD_SET_CGRAM_ADDR         0x40
#define LCD_CMD_SET_DDRAM_ADDR         0x80

/* Control flags */
#define LCD_FLAG_DISPLAY_ON            0x04
#define LCD_FLAG_DISPLAY_OFF           0x00
#define LCD_FLAG_CURSOR_ON             0x02
#define LCD_FLAG_CURSOR_OFF            0x00
#define LCD_FLAG_BLINK_ON              0x01
#define LCD_FLAG_BLINK_OFF             0x00

#define LCD_FLAG_ENTRY_LEFT            0x02
#define LCD_FLAG_ENTRY_SHIFT_DECREMENT 0x00

#define LCD_FLAG_4BIT_MODE             0x00
#define LCD_FLAG_2_LINE                0x08
#define LCD_FLAG_5x8_DOTS              0x00

#define LCD_BACKLIGHT_ON               0x08
#define LCD_BACKLIGHT_OFF              0x00

/**
  * @brief  Initialize LCD 1602 via PCF8574 I2C.
  * @param  hi2c: Pointer to I2C handle
  * @param  addr_7bit: 7-bit address of PCF8574 (0x27 or 0x3F)
  * @return 1 on success, 0 if device not responding
  */
uint8_t lcd_init(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

/**
  * @brief  Clear display and return cursor to home (0,0).
  */
void lcd_clear(void);

/**
  * @brief  Set cursor position.
  * @param  row: 0 or 1
  * @param  col: 0 to 15
  */
void lcd_set_cursor(uint8_t row, uint8_t col);

/**
  * @brief  Print null-terminated string to LCD at current cursor.
  * @param  str: Pointer to string
  */
void lcd_print_string(const char *str);

/**
  * @brief  Print integer number to LCD.
  * @param  num: Integer value
  */
void lcd_print_number(int32_t num);

/**
  * @brief  Print float value with specified decimal places.
  * @param  num: Float value
  * @param  decimals: Number of decimal places (e.g. 1 or 2)
  */
void lcd_print_float(float num, uint8_t decimals);

/**
  * @brief  Send low-level command to LCD.
  * @param  cmd: Command byte
  */
void lcd_send_cmd(uint8_t cmd);

/**
  * @brief  Send data character to LCD.
  * @param  data: ASCII character byte
  */
void lcd_send_data(uint8_t data);

/**
  * @brief  Turn backlight ON or OFF.
  * @param  state: 1 for ON, 0 for OFF
  */
void lcd_set_backlight(uint8_t state);

/**
  * @brief  Check if LCD is initialized and connected.
  * @return 1 if connected, 0 otherwise
  */
uint8_t lcd_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif /* __LCD_H */
