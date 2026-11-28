/**
  ******************************************************************************
  * @file           : Inc/i2c_scan.h
  * @brief          : Header for I2C Bus Scanner (Step 3.4 - Ngan's Task)
  ******************************************************************************
  */

#ifndef __I2C_SCAN_H
#define __I2C_SCAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define I2C_ADDR_DHT20_DEFAULT   0x38
#define I2C_ADDR_LCD_PCF8574_1   0x27
#define I2C_ADDR_LCD_PCF8574_2   0x3F

typedef struct {
    uint8_t count;
    uint8_t found_addresses[128];
    uint8_t dht20_detected;
    uint8_t lcd_detected;
    uint8_t lcd_address;
} I2C_ScanResult_t;

/**
  * @brief  Scan all 7-bit I2C addresses (1 to 127) using HAL_I2C_IsDeviceReady.
  *         Prints diagnostic information via UART.
  * @param  hi2c: Pointer to I2C handle
  * @return I2C_ScanResult_t containing scan summary
  */
I2C_ScanResult_t I2C_Scan_Bus(I2C_HandleTypeDef *hi2c);

/**
  * @brief  Check if a specific 7-bit address device is connected.
  * @param  hi2c: Pointer to I2C handle
  * @param  addr_7bit: 7-bit target address (e.g. 0x38)
  * @return 1 if ready, 0 if not responding
  */
uint8_t I2C_Scan_IsDevicePresent(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

/**
  * @brief  Get auto-detected LCD address (0x27 or 0x3F).
  * @param  hi2c: Pointer to I2C handle
  * @return LCD 7-bit address, or 0 if not found
  */
uint8_t I2C_Scan_GetLCDAddress(I2C_HandleTypeDef *hi2c);

#ifdef __cplusplus
}
#endif

#endif /* __I2C_SCAN_H */
