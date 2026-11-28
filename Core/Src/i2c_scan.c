/**
  ******************************************************************************
  * @file           : Src/i2c_scan.c
  * @brief          : Implementation of I2C Bus Scanner & Recovery (Step 3.4 - Ngan)
  ******************************************************************************
  */

#include "i2c_scan.h"
#include <stdio.h>
#include <string.h>

void I2C_Bus_Recover(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == NULL)
    {
        return;
    }

    HAL_I2C_DeInit(hi2c);
    HAL_I2C_Init(hi2c);
}

I2C_ScanResult_t I2C_Scan_Bus(I2C_HandleTypeDef *hi2c)
{
    I2C_ScanResult_t result;
    memset(&result, 0, sizeof(result));

    if (hi2c == NULL)
    {
        return result;
    }

    /* If BUSY flag is stuck prior to scan, recover bus immediately */
    if (__HAL_I2C_GET_FLAG(hi2c, I2C_FLAG_BUSY) != RESET)
    {
        I2C_Bus_Recover(hi2c);
    }

    printf("\r\n=========================================\r\n");
    printf("   [I2C BUS SCANNER - STEP 3.4]\r\n");
    printf("Scanning 7-bit addresses (0x01 - 0x7F)...\r\n");
    printf("=========================================\r\n");

    for (uint8_t addr = 1U; addr < 128U; addr++)
    {
        /*
         * STM32 HAL requires 7-bit address shifted left by 1 bit (addr << 1)
         * because bit 0 represents the R/W bit on the wire.
         */
        HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr << 1), 2U, 15U);

        if (status == HAL_OK)
        {
            if (result.count < sizeof(result.found_addresses))
            {
                result.found_addresses[result.count] = addr;
            }
            result.count++;

            printf(" -> Found device at 7-bit: 0x%02X (8-bit HAL: 0x%02X)", addr, (unsigned int)(addr << 1));

            if (addr == I2C_ADDR_DHT20_DEFAULT)
            {
                result.dht20_detected = 1U;
                printf(" [DHT20 Sensor]");
            }
            else if ((addr >= 0x20U && addr <= 0x27U) || (addr >= 0x39U && addr <= 0x3FU && addr != I2C_ADDR_LCD_GROVE_RGB))
            {
                result.lcd_detected = 1U;
                if (result.lcd_address == 0U)
                {
                    result.lcd_address = addr;
                }
                printf(" [I2C LCD PCF8574]");
            }
            else if (addr == I2C_ADDR_LCD_GROVE_RGB)
            {
                result.lcd_detected = 1U;
                if (result.lcd_address == 0U)
                {
                    result.lcd_address = addr;
                }
                printf(" [Grove I2C LCD]");
            }
            else
            {
                printf(" [Other I2C Device]");
            }
            printf("\r\n");
        }
    }

    printf("-----------------------------------------\r\n");
    printf("Scan complete. Total devices found: %u\r\n", (unsigned int)result.count);
    if (result.dht20_detected)
    {
        printf(" -> DHT20 : OK (0x%02X)\r\n", I2C_ADDR_DHT20_DEFAULT);
    }
    else
    {
        printf(" -> DHT20 : NOT DETECTED (Check PB8=SCL, PB9=SDA, VCC, GND)\r\n");
    }

    if (result.lcd_detected)
    {
        printf(" -> LCD   : OK (0x%02X)\r\n", result.lcd_address);
    }
    else
    {
        printf(" -> LCD   : NOT DETECTED\r\n");
    }
    printf("=========================================\r\n\r\n");

    return result;
}

uint8_t I2C_Scan_IsDevicePresent(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    if (hi2c == NULL)
    {
        return 0U;
    }
    return (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr_7bit << 1), 2U, 15U) == HAL_OK) ? 1U : 0U;
}

uint8_t I2C_Scan_GetLCDAddress(I2C_HandleTypeDef *hi2c)
{
    /* Priority 1: OhStem LCD 1602 default (0x21), generic PCF8574 (0x27, 0x3F), Grove (0x3E) */
    const uint8_t common_addrs[] = {
        I2C_ADDR_LCD_OHSTEM,
        I2C_ADDR_LCD_PCF8574_1,
        I2C_ADDR_LCD_PCF8574_2,
        I2C_ADDR_LCD_GROVE_RGB
    };
    for (uint8_t i = 0U; i < sizeof(common_addrs); i++)
    {
        if (I2C_Scan_IsDevicePresent(hi2c, common_addrs[i]))
        {
            return common_addrs[i];
        }
    }

    /* Priority 2: Any other PCF8574(A) A0..A2 jumper combination (0x20..0x26, 0x39..0x3D) */
    for (uint8_t addr = 0x20U; addr <= 0x27U; addr++)
    {
        if (I2C_Scan_IsDevicePresent(hi2c, addr))
        {
            return addr;
        }
    }
    for (uint8_t addr = 0x39U; addr <= 0x3FU; addr++)
    {
        if (I2C_Scan_IsDevicePresent(hi2c, addr))
        {
            return addr;
        }
    }
    return 0U;
}
