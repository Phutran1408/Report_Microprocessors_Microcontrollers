/**
  ******************************************************************************
  * @file           : Src/i2c_scan.c
  * @brief          : Implementation of I2C Bus Scanner (Step 3.4 - Ngan's Task)
  ******************************************************************************
  */

#include "i2c_scan.h"

I2C_ScanResult_t I2C_Scan_Bus(I2C_HandleTypeDef *hi2c)
{
    I2C_ScanResult_t result;
    memset(&result, 0, sizeof(result));

    printf("\r\n=========================================\r\n");
    printf("   [I2C BUS SCANNER - STEP 3.4]\r\n");
    printf("Scanning 7-bit addresses (0x01 - 0x7F)...\r\n");
    printf("=========================================\r\n");

    for (uint8_t addr = 1; addr < 128; addr++)
    {
        /*
         * TECHNICAL NOTE (from BTL Guide Section 4.2.A):
         * STM32 HAL requires 7-bit address shifted left by 1 bit (addr << 1)
         * because bit 0 represents the Read/Write direction.
         */
        HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr << 1), 1, 10);

        if (status == HAL_OK)
        {
            result.found_addresses[result.count++] = addr;
            printf(" -> Found device at 7-bit addr: 0x%02X (HAL 8-bit: 0x%02X)", addr, addr << 1);

            if (addr == I2C_ADDR_DHT20_DEFAULT)
            {
                result.dht20_detected = 1;
                printf(" [DHT20 Sensor]");
            }
            else if (addr == I2C_ADDR_LCD_PCF8574_1 || addr == I2C_ADDR_LCD_PCF8574_2)
            {
                result.lcd_detected = 1;
                result.lcd_address = addr;
                printf(" [I2C LCD PCF8574]");
            }
            else
            {
                printf(" [Unknown I2C Device]");
            }
            printf("\r\n");
        }
    }

    printf("-----------------------------------------\r\n");
    printf("Scan complete. Total devices detected: %d\r\n", result.count);
    if (result.dht20_detected)
    {
        printf(" -> DHT20: OK (0x%02X)\r\n", I2C_ADDR_DHT20_DEFAULT);
    }
    else
    {
        printf(" -> DHT20: NOT DETECTED (Check wiring: PB8=SCL, PB9=SDA, 3.3V/5V, GND)\r\n");
    }

    if (result.lcd_detected)
    {
        printf(" -> LCD: OK (0x%02X)\r\n", result.lcd_address);
    }
    else
    {
        printf(" -> LCD: NOT DETECTED (Optional/Unconnected)\r\n");
    }
    printf("=========================================\r\n\r\n");

    return result;
}

uint8_t I2C_Scan_IsDevicePresent(I2C_HandleTypeDef *hi2c, uint8_t addr_7bit)
{
    return (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(addr_7bit << 1), 1, 10) == HAL_OK);
}

uint8_t I2C_Scan_GetLCDAddress(I2C_HandleTypeDef *hi2c)
{
    if (I2C_Scan_IsDevicePresent(hi2c, I2C_ADDR_LCD_PCF8574_1))
    {
        return I2C_ADDR_LCD_PCF8574_1;
    }
    if (I2C_Scan_IsDevicePresent(hi2c, I2C_ADDR_LCD_PCF8574_2))
    {
        return I2C_ADDR_LCD_PCF8574_2;
    }
    return 0;
}
