/**
  ******************************************************************************
  * @file           : Inc/i2c_scan.h
  * @brief          : Header for I2C Bus Scanner & Bus Recovery (Step 3.4 - Ngan)
  ******************************************************************************
  */

#ifndef __I2C_SCAN_H
#define __I2C_SCAN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

#define I2C_ADDR_DHT20_DEFAULT   0x38U
#define I2C_ADDR_LCD_OHSTEM      0x21U
#define I2C_ADDR_LCD_PCF8574_1   0x27U
#define I2C_ADDR_LCD_PCF8574_2   0x3FU
#define I2C_ADDR_LCD_GROVE_RGB   0x3EU

typedef struct {
    uint8_t count;
    uint8_t found_addresses[16];
    uint8_t dht20_detected;
    uint8_t lcd_detected;
    uint8_t lcd_address;
} I2C_ScanResult_t;

/**
  * @brief  Scan all 7-bit I2C addresses (1 to 127) using HAL_I2C_IsDeviceReady.
  *         Prints diagnostic summary via UART (USART2).
  * @param  hi2c: Pointer to I2C handle
  * @return I2C_ScanResult_t containing detected addresses
  */
I2C_ScanResult_t I2C_Scan_Bus(I2C_HandleTypeDef *hi2c);

/**
  * @brief  Check if a specific 7-bit address device responds on I2C bus.
  * @param  hi2c: Pointer to I2C handle
  * @param  addr_7bit: 7-bit target address (shifted left internally: addr << 1)
  * @return 1 if ready, 0 if not responding
  */
uint8_t I2C_Scan_IsDevicePresent(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit);

/**
  * @brief  Auto-detect connected LCD 7-bit address (0x27, 0x3F, or 0x3E).
  * @param  hi2c: Pointer to I2C handle
  * @return Detected 7-bit LCD address, or 0 if not found
  */
uint8_t I2C_Scan_GetLCDAddress(I2C_HandleTypeDef *hi2c);

/**
  * @brief  Recover I2C1 bus if BUSY flag locks up due to noise or reset mid-frame.
  * @param  hi2c: Pointer to I2C handle
  */
void I2C_Bus_Recover(I2C_HandleTypeDef *hi2c);

#ifdef __cplusplus
}
#endif

#endif /* __I2C_SCAN_H */
